#ifndef CO2_Gadget_MQTT_h
#define CO2_Gadget_MQTT_h

// clang-format off
/*****************************************************************************************************/
/*********                                                                                   *********/
/*********                            SETUP MQTT FUNCTIONALITY                               *********/
/*********                                                                                   *********/
/*****************************************************************************************************/
// clang-format on
#ifdef SUPPORT_MQTT
#include <PubSubClient.h>
#include <lwip/dns.h>
#include <lwip/sockets.h>
#include <lwip/tcpip.h>

// Forward declarations
bool publishMQTTDiscovery(int qos);
void mqttClientLoop();

// #define DEBUG_MQTT_SENDING

// Discovery is sent one topic per loop(): all of them together do not fit in the TCP send buffer
static uint8_t mqttDiscoveryNext = 0;   // Next topic to send
static uint8_t mqttDiscoveryIndex = 0;  // Position in the list of publishMQTTDiscovery()

char charPublish[20];

// WiFiClient::write() waits up to 10 s per call when the send buffer is full, which happens when the network
// goes down without closing the connection. This one never waits: the message is lost instead.
class MQTTNetClient : public WiFiClient {
   public:
    using WiFiClient::write;

    void adopt(int socketFd) { WiFiClient::operator=(WiFiClient(socketFd)); }

    bool canSend() {  // true if at least half of the send buffer is free
        if (!_connected) return false;
        return socketWritable(fd());
    }

    size_t write(const uint8_t *buf, size_t size) override {
        if (!_connected || fd() < 0) return 0;
        int sent = send(fd(), buf, size, MSG_DONTWAIT);
        if (sent == (int)size) return size;
        // A message cut in half breaks the MQTT stream, so only a message not sent at all keeps the connection
        if (sent >= 0 || (errno != EAGAIN && errno != ENOMEM)) stop();
        return 0;
    }

    void waitClosed(uint32_t timeoutMs) {  // Until the other end closes the connection. Discards received data
        uint8_t discard[32];
        const unsigned long started = millis();
        while (_connected && (millis() - started < timeoutMs)) {
            int received = recv(fd(), discard, sizeof(discard), MSG_DONTWAIT);
            if (received == 0 || (received < 0 && errno != EAGAIN)) return;
            if (received < 0) delay(5);
        }
    }

    static bool socketWritable(int socketFd) {
        fd_set writeSet;
        struct timeval noWait = {0, 0};
        FD_ZERO(&writeSet);
        FD_SET(socketFd, &writeSet);
        return select(socketFd + 1, NULL, &writeSet, NULL, &noWait) > 0;
    }
};

MQTTNetClient espClient;
PubSubClient mqttClient(espClient);

#define MQTT_DELIVERY_TIMEOUT_MS 4000  // Only used up if something is lost. lwIP repeats a lost packet after 2-3 s

// publish() only queues the messages, and turning the radio off loses those not delivered yet. The broker
// closes the connection when it reads the DISCONNECT, which it does after everything sent before it.
void disconnectMQTTForDeepSleep() {
    if (!mqttClient.connected()) return;
    mqttClient.loop();
    const uint8_t disconnectPacket[] = {MQTTDISCONNECT, 0};
    espClient.setNoDelay(true);  // Send all the queue now, without waiting for the reply to the first message
    if (espClient.write(disconnectPacket, sizeof(disconnectPacket))) espClient.waitClosed(MQTT_DELIVERY_TIMEOUT_MS);
    espClient.stop();
}

#define MQTT_PORT 1883
#define MQTT_TCP_TIMEOUT_MS 10000  // Does not block loop(). Long enough for lwIP to repeat a lost SYN (3 s)
#define MQTT_REPLY_TIMEOUT_S 2     // Does block loop(): maximum wait for the broker reply once TCP is connected

// The TCP connection to the broker is made in steps, one per loop(), because WiFiClient::connect() blocks for
// 3 s if the broker does not answer and the DNS lookup for 14 s or more if the DNS server does not.
enum MQTTConnectStep : uint8_t { MQTT_STEP_IDLE,
                                 MQTT_STEP_DNS,
                                 MQTT_STEP_TCP };
static MQTTConnectStep mqttConnectStep = MQTT_STEP_IDLE;
static int mqttConnectSocket = -1;
static unsigned long mqttConnectStarted = 0;
static String mqttConnectHost;  // Only changed when there is no DNS lookup in progress
static ip_addr_t mqttConnectAddr;
static volatile int8_t mqttDnsResult = 0;  // 0: pending, 1: found, -1: failed

static void mqttDnsFound(const char *name, const ip_addr_t *addr, void *arg) {  // Runs in the lwIP task
    if (addr) mqttConnectAddr = *addr;
    mqttDnsResult = addr ? 1 : -1;
}

static void mqttDnsStart(void *arg) {  // Runs in the lwIP task
    err_t err = dns_gethostbyname(mqttConnectHost.c_str(), &mqttConnectAddr, mqttDnsFound, NULL);
    if (err != ERR_INPROGRESS) mqttDnsResult = (err == ERR_OK) ? 1 : -1;  // ERR_OK: IP address or cached name
}

static void mqttCloseConnectSocket() {
    if (mqttConnectSocket >= 0) close(mqttConnectSocket);
    mqttConnectSocket = -1;
}

// Returns 1 when espClient is connected to the broker, -1 if it failed and 0 while in progress
static int8_t mqttTcpConnectLoop() {
    if (mqttConnectStep == MQTT_STEP_IDLE) {
        mqttConnectHost = mqttBroker;
        mqttDnsResult = 0;
        mqttConnectStep = MQTT_STEP_DNS;
        if (tcpip_callback(mqttDnsStart, NULL) != ERR_OK) mqttDnsResult = -1;
        return 0;
    }

    if (mqttConnectStep == MQTT_STEP_DNS) {
        if (mqttDnsResult == 0) return 0;  // lwIP always ends the lookup, found or not
        mqttConnectStep = MQTT_STEP_IDLE;
        if (mqttConnectHost != mqttBroker) return 0;  // Broker changed meanwhile, start again
        if (mqttDnsResult < 0) return -1;
        mqttConnectSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (mqttConnectSocket < 0) return -1;
        fcntl(mqttConnectSocket, F_SETFL, fcntl(mqttConnectSocket, F_GETFL, 0) | O_NONBLOCK);
        struct sockaddr_in server = {};
        server.sin_family = AF_INET;
        server.sin_port = htons(MQTT_PORT);
        server.sin_addr.s_addr = ip_2_ip4(&mqttConnectAddr)->addr;
        if (connect(mqttConnectSocket, (struct sockaddr *)&server, sizeof(server)) < 0 && errno != EINPROGRESS) {
            mqttCloseConnectSocket();
            return -1;
        }
        mqttConnectStarted = millis();
        mqttConnectStep = MQTT_STEP_TCP;
        return 0;
    }

    // MQTT_STEP_TCP
    if (!MQTTNetClient::socketWritable(mqttConnectSocket)) {
        if (millis() - mqttConnectStarted < MQTT_TCP_TIMEOUT_MS) return 0;
        mqttCloseConnectSocket();
        mqttConnectStep = MQTT_STEP_IDLE;
        return -1;
    }
    mqttConnectStep = MQTT_STEP_IDLE;
    int socketError = 0;
    socklen_t len = sizeof(socketError);
    if (getsockopt(mqttConnectSocket, SOL_SOCKET, SO_ERROR, &socketError, &len) < 0 || socketError != 0) {
        mqttCloseConnectSocket();
        return -1;
    }
    espClient.adopt(mqttConnectSocket);  // espClient closes it from now on
    mqttConnectSocket = -1;
    return 1;
}
#endif

void mqttReconnect() {
#ifdef SUPPORT_MQTT
    static uint64_t timeStamp = 0;
    const uint16_t secondsBetweenRetries = 15;
    const uint16_t maxMQTTConnectionRetries = 2;  // After this many failures in a row wait timeToRetryTroubledMQTT
    static uint16_t mqttConnectionRetries = 0;
    if (troubledWIFI || troubledMQTT || mqttClient.connected()) return;

    if (mqttConnectStep == MQTT_STEP_IDLE) {
        if (millis() - timeStamp < (secondsBetweenRetries * 1000)) return;  // Max one try each secondsBetweenRetries
        timeStamp = millis();
        Serial.printf("-->[MQTT] Attempting MQTT connection...\n");
    }

    int8_t tcpResult = mqttTcpConnectLoop();
    if (tcpResult == 0) return;  // Still in progress, continue on next loop

    if (tcpResult > 0) mqttClient.setSocketTimeout(MQTT_REPLY_TIMEOUT_S);
    // espClient is already connected, so this only waits for the reply of the broker
    if (tcpResult > 0 && mqttClient.connect((mqttClientId).c_str(), (mqttUser).c_str(), (mqttPass).c_str())) {
        mqttConnectionRetries = 0;
        mqttDiscoveryNext = 0;  // If discovery was cut by a disconnection, send all of it again
        Serial.printf("-->[MQTT] Connected. rootTopic: %s\n", rootTopic.c_str());
        String subscriptionTopic = rootTopic + "/calibration";
        mqttClient.subscribe((subscriptionTopic).c_str());
        printf("-->[MQTT] Suscribing to: %s\n", subscriptionTopic.c_str());
        subscriptionTopic = rootTopic + "/ambientpressure";
        mqttClient.subscribe((subscriptionTopic).c_str());
        printf("-->[MQTT] Suscribing to: %s\n", subscriptionTopic.c_str());
        return;
    }

    ++mqttConnectionRetries;
    // Possible States: https://pubsubclient.knolleary.net/api#state
    Serial.printf("-->[MQTT] Not possible to connect to %s. Connection status: %d. (%d of %d retries)\n", mqttBroker.c_str(),
                  tcpResult < 0 ? MQTT_CONNECT_FAILED : mqttClient.state(), mqttConnectionRetries, maxMQTTConnectionRetries);
    if (mqttConnectionRetries >= maxMQTTConnectionRetries) {
        troubledMQTT = true;
        timeTroubledMQTT = millis();
        Serial.printf("-->[MQTT] Max retries to connect to MQTT broker reached, will try later...\n");
    }
#endif
}

// Function called when data is received via MQTT
void callbackMQTT(char *topic, byte *message, unsigned int length) {
    Serial.print("-->[MQTT] Message arrived on topic: ");
    Serial.print(topic);
    Serial.print(". Payload: ");
    String messageTemp;
    String topicToLookAt;

    for (int i = 0; i < length; i++) {
        Serial.print((char)message[i]);
        messageTemp += (char)message[i];
    }
    Serial.println();

    topicToLookAt = rootTopic + "/calibration";

    if (strcmp(topic, topicToLookAt.c_str()) == 0) {
        calibrationValue = messageTemp.toInt();
        printf("-->[MQTT] Received calibration command with value %d\n", calibrationValue);
        pendingCalibration = true;
    }

    topicToLookAt = rootTopic + "/ambientpressure";

    if (strcmp(topic, topicToLookAt.c_str()) == 0) {
        ambientPressureValue = messageTemp.toInt();
        printf("-->[MQTT] Received ambient pressure with value %d\n", ambientPressureValue);
        pendingAmbientPressure = true;
    }
}

void publishIntMQTT(String topic, int64_t payload) {
#ifdef SUPPORT_MQTT
    dtostrf(payload, 0, 0, charPublish);
    topic = rootTopic + topic;
    if (!inMenu) {
#ifdef DEBUG_MQTT_SENDING
        Serial.printf("-->[MQTT] Publishing %d to ", payload);
        Serial.println("topic: " + topic);
#endif
    }
    mqttClient.publish((topic).c_str(), charPublish);
#endif
}

void publishFloatMQTT(String topic, float payload) {
#ifdef SUPPORT_MQTT
    dtostrf(payload, 0, 2, charPublish);
    topic = rootTopic + topic;
    if (!inMenu) {
#ifdef DEBUG_MQTT_SENDING
        Serial.printf("-->[MQTT] Publishing %.0f to ", payload);
        Serial.println("topic: " + topic);
#endif
    }
    mqttClient.publish((topic).c_str(), charPublish);
#endif
}

void publishStrMQTT(String topic, String payload) {
#ifdef SUPPORT_MQTT
    topic = rootTopic + topic;
    if (!inMenu) {
#ifdef DEBUG_MQTT_SENDING
        Serial.printf("-->[MQTT] Publishing %s to ", payload.c_str());
        Serial.println("topic: " + topic);
#endif
    }
    mqttClient.publish(topic.c_str(), payload.c_str());
#endif
}

void publishStrDiscoveryMQTT(String topic, String payload, int qos) {
#ifdef SUPPORT_MQTT
    if (!inMenu) {
#ifdef DEBUG_MQTT_SENDING
        Serial.printf("-->[MQTT] Publishing discovery %s to ", payload.c_str());
        Serial.println("topic: " + topic);
#endif
    }
    mqttClient.publish(topic.c_str(), payload.c_str(), true);
#endif
}

String getMQTTDiscoveryObjectId(String devicePrefix, String field) {
    String source = devicePrefix + "_" + field;
    String objectId = "";
    bool lastWasSeparator = false;

    source.toLowerCase();
    for (uint16_t i = 0; i < source.length(); ++i) {
        char c = source.charAt(i);
        if (((c >= 'a') && (c <= 'z')) || ((c >= '0') && (c <= '9'))) {
            objectId += c;
            lastWasSeparator = false;
        } else if (!lastWasSeparator && objectId.length() > 0) {
            objectId += "_";
            lastWasSeparator = true;
        }
    }

    while (objectId.endsWith("_")) {
        objectId.remove(objectId.length() - 1);
    }

    if (objectId.length() == 0) {
        objectId = "co2_gadget_" + field;
        objectId.toLowerCase();
    }
    return objectId;
}

bool isMQTTDiscoveryPlaceholderName(String value) {
    value.trim();
    value.toLowerCase();
    return (value.length() == 0) || (value == "unnamed_device") || (value == "unknown");
}

String getMQTTDiscoveryDeviceName() {
    String deviceName = String(hostName);
    if (isMQTTDiscoveryPlaceholderName(deviceName)) {
        deviceName = String(UNITHOSTNAME);
    }
    if (isMQTTDiscoveryPlaceholderName(deviceName)) {
        deviceName = String(rootTopic);
    }
    if (isMQTTDiscoveryPlaceholderName(deviceName)) {
        deviceName = "CO2-Gadget";
    }
    deviceName.trim();
    return deviceName;
}

bool sendMQTTDiscoveryTopic(String deviceClass, String stateClass, String entityCategory,
                            String group, String field, String name, String icon, String unit,
                            int qos) {
    if (mqttDiscoveryIndex++ != mqttDiscoveryNext) return true;  // Already sent or not its turn yet

    String version = String(CO2_GADGET_VERSION) + String(CO2_GADGET_REV) + " (" + String(FLAVOUR) + ")";
    String hw_version = String(FLAVOUR);

    String maintopic = String(rootTopic);
    String deviceName = getMQTTDiscoveryDeviceName();
    String objectId = getMQTTDiscoveryObjectId(deviceName, field);
    String entityDomain = (field == "problem") ? "binary_sensor" : "sensor";

    String topicFull;
    String configTopic;
    String payload;

    configTopic = field;

    if (field == "problem") {  // Special binary sensor which is based on error topic
        topicFull = discoveryTopic + "binary_sensor/" + maintopic + "/" + configTopic + "/config";
    } else {
        topicFull = discoveryTopic + "sensor/" + maintopic + "/" + configTopic + "/config";
    }

    /* See https://www.home-assistant.io/docs/mqtt/discovery/ */
    payload = String("{") +
              "\"~\": \"" + maintopic + "\"," +
              "\"unique_id\": \"" + maintopic + "-" + configTopic + "\"," +
              "\"default_entity_id\": \"" + entityDomain + "." + objectId + "\"," +
              "\"name\": \"" + name + "\",";

    if (icon != "") {
        payload += "\"icon\": \"mdi:" + icon + "\",";
    }

    if (unit != "") {
        payload += "\"unit_of_measurement\": \"" + unit + "\",";
    }

    if (field == "problem") {  // Special binary sensor which is based on error topic
        payload += "\"state_topic\": \"~/error\",";
        payload += "\"value_template\": \"{{ 'OFF' if 'no error' in value else 'ON'}}\",";
    } else {
        payload += "\"state_topic\": \"~/" + field + "\",";
    }

    if (deviceClass != "") {
        payload += "\"device_class\": \"" + deviceClass + "\",";
    }

    if (stateClass != "") {
        payload += "\"state_class\": \"" + stateClass + "\",";
    }

    if (entityCategory != "") {
        payload += "\"entity_category\": \"" + entityCategory + "\",";
    }

    payload += String("\"device\": {") +
               "\"identifiers\": [\"" + maintopic + "\"]," +
               "\"name\": \"" + deviceName + "\"," +
               "\"model\": \"CO2 Gadget\"," +
               "\"manufacturer\": \"emariete.com\"," +
               "\"hw_version\": \"" + hw_version + "\"," +
               "\"sw_version\": \"" + version + "\"," +
               "\"configuration_url\": \"http://" + WiFi.localIP().toString() + "\"" +
               "}" +
               "}";

    publishStrDiscoveryMQTT(topicFull, payload, qos);
    return true;
}

// Sends the next discovery topic. Sets mqttDiscoverySent after the last one
bool publishMQTTDiscovery(int qos) {
#ifdef SUPPORT_MQTT
    bool allSendsSuccessed = false;

    if (!mqttClient.connected()) {
        Serial.println("-->[MQTT] Unable to send MQTT Discovery Topics, we are not connected to the MQTT broker!");
        return false;
    }
    if (!espClient.canSend()) return false;  // Try again on next loop
    // Only the first reading tells if there is temperature and humidity, see hasClimate()
    if (isOnlyParticles() && !lastParticleReadingSec) return false;
    if (isWaitingForParticlesUART()) return false;
    mqttDiscoveryIndex = 0;

    // clang-format off
    // TO-DO: Add MAC Address, Hostname, IP and Status to discovery. Don't know why they are not working (home assistant doesn't show them)
    //
    //                                          Device Class        | State Class       | Entity Category   | Group  | Field        | User Friendly Name    | Icon                      | Unit
    allSendsSuccessed |= sendMQTTDiscoveryTopic("",                 "",                  "diagnostic",       "",      "uptime",      "Uptime",               "clock-time-eight-outline", "",         qos);
    // allSendsSuccessed |= sendMQTTDiscoveryTopic("",                 "",                  "diagnostic",       "",      "MAC",         "MAC Address",          "network-outline",          "",         qos);
    // allSendsSuccessed |= sendMQTTDiscoveryTopic("",                 "",                  "diagnostic",       "",      "hostname",    "Hostname",             "network-outline",          "",         qos);
    allSendsSuccessed |= sendMQTTDiscoveryTopic("",                 "measurement",       "diagnostic",       "",      "freeMem",     "Free Memory",          "memory",                   "B",        qos);
    allSendsSuccessed |= sendMQTTDiscoveryTopic("",                 "measurement",       "diagnostic",       "",      "maxAllocHeap", "Largest Free Block",  "memory",                   "B",        qos);
    allSendsSuccessed |= sendMQTTDiscoveryTopic("",                 "measurement",       "diagnostic",       "",      "loopMaxMs",   "Max Loop Time",        "timer-outline",            "ms",       qos);
    allSendsSuccessed |= sendMQTTDiscoveryTopic("",                 "",                  "diagnostic",       "",      "wifiRSSI",    "Wi-Fi RSSI",           "wifi",                     "dBm",      qos);
    // allSendsSuccessed |= sendMQTTDiscoveryTopic("",                 "",                  "diagnostic",       "",      "IP",          "IP",                   "network-outline",          "",         qos);
    // allSendsSuccessed |= sendMQTTDiscoveryTopic("",                 "",                  "diagnostic",       "",      "status",      "Status",               "list-status",              "",         qos);
    allSendsSuccessed |= sendMQTTDiscoveryTopic("battery",          "measurement",       "diagnostic",       "",      "battery",     "Battery",              "",                         "%",        qos);
    allSendsSuccessed |= sendMQTTDiscoveryTopic("voltage",          "measurement",       "diagnostic",       "",      "voltage",     "Voltage",              "",                         "V",        qos);

    if (!isOnlyParticles()) {
        allSendsSuccessed |= sendMQTTDiscoveryTopic("carbon_dioxide",   "",                  "",                "",      "co2",         "CO2",                  "molecule-co2",                         "ppm",      qos);
    }
    if (hasClimate()) {
        allSendsSuccessed |= sendMQTTDiscoveryTopic("temperature",      "",                  "",                "",      "temp",        "Temperature",          "temperature-celsius",                  "°C",       qos);
        allSendsSuccessed |= sendMQTTDiscoveryTopic("humidity",         "",                  "",                "",      "humi",        "Humidity",             "water-percent",                        "%",        qos);
    }
    if (hasParticleSensor()) {
        // clang-format off
        if (hasPM1())
            allSendsSuccessed |= sendMQTTDiscoveryTopic("pm1",          "measurement",       "",                "",      "pm1",         "PM1.0",                "air-filter",                           "\u00b5g/m\u00b3", qos);
        allSendsSuccessed |= sendMQTTDiscoveryTopic("pm25",         "measurement",       "",                "",      "pm25",        "PM2.5",                "air-filter",                           "\u00b5g/m\u00b3", qos);
        if (hasPM4())
            allSendsSuccessed |= sendMQTTDiscoveryTopic("",             "measurement",       "",                "",      "pm4",         "PM4.0",                "air-filter",                           "\u00b5g/m\u00b3", qos);
        if (hasPM10())
            allSendsSuccessed |= sendMQTTDiscoveryTopic("pm10",         "measurement",       "",                "",      "pm10",        "PM10",                 "air-filter",                           "\u00b5g/m\u00b3", qos);
        // clang-format on
    }
    // allSendsSuccessed |= sendMQTTDiscoveryTopic("",              "",                  "diagnostic",       "",      "error",       "Error",                "alert-circle-outline",     "",         qos);
    // allSendsSuccessed |= sendMQTTDiscoveryTopic("",              "",                  "diagnostic",       "",      "json",        "JSON",                 "code-json",                "",         qos);
    // allSendsSuccessed |= sendMQTTDiscoveryTopic("",              "",                  "",                 "",      "problem",     "Problem",              "alert-outline",            "",         qos);  // Special binary sensor which is based on error topic
    // clang-format on

    if (++mqttDiscoveryNext >= mqttDiscoveryIndex) {
        mqttDiscoveryNext = 0;
        mqttDiscoverySent = true;
        Serial.println("-->[MQTT] Successfully published all MQTT Discovery topics");
    }
    return allSendsSuccessed;
#endif
}

void initMQTT() {
#ifdef SUPPORT_MQTT
    if (activeMQTT) {
        if (!activeWIFI) {
            activeMQTT = false;
            return;
        }
        if (mqttClient.connected()) {
            mqttClient.disconnect();
        }
        if (mqttConnectStep == MQTT_STEP_TCP) {  // The broker may have changed
            mqttCloseConnectSocket();
            mqttConnectStep = MQTT_STEP_IDLE;
        }
        Serial.printf("-->[MQTT] Initializing MQTT to broker IP: %s\n", mqttBroker.c_str());
        mqttClient.setServer(mqttBroker.c_str(), MQTT_PORT);
        mqttClient.setCallback(callbackMQTT);
        mqttClient.setBufferSize(1024);

        mqttReconnect();
        mqttClientLoop();
    }
#endif
}

void publishMQTTLogData(String logData) {
#ifdef SUPPORT_MQTT
    // if (activeMQTT && !troubledMQTT && !troubledWIFI && (WiFi.status() == WL_CONNECTED) && mqttClient.connected()) {
    //     publishStrMQTT("/log", logData);
    // }
#endif
}

void publishMQTTAlarms() {
    // In RTC memory, so that the hysteresis works between wakes from deep sleep
    RTC_DATA_ATTR static bool MQTTOrangeAlarm = false;
    RTC_DATA_ATTR static bool MQTTRedAlarm = false;
    static bool MQTTGreenAlarm = false;
    // Not in RTC memory: after every restart or wake the three states are sent, changed or not, because the
    // last message may have been lost and the broker may still have an old "ON"
    static bool sendAll = true;

    const bool green = !sensorDataLost && (co2 < co2OrangeRange);  // Without data, the three are off
    const bool orange = co2 >= co2OrangeRange - (MQTTOrangeAlarm ? PIN_HYSTERESIS : 0);
    const bool red = co2 > co2RedRange - (MQTTRedAlarm ? PIN_HYSTERESIS : 0);

    if (sendAll || green != MQTTGreenAlarm) publishStrMQTT("/green", green ? "ON" : "OFF");
    if (sendAll || orange != MQTTOrangeAlarm) publishStrMQTT("/orange", orange ? "ON" : "OFF");
    if (sendAll || red != MQTTRedAlarm) publishStrMQTT("/red", red ? "ON" : "OFF");

    MQTTGreenAlarm = green;
    MQTTOrangeAlarm = orange;
    MQTTRedAlarm = red;
    sendAll = false;
}

void publishMQTTSystemData() {
    publishStrMQTT("/uptime", getReliableUptimeFormatted());
    publishFloatMQTT("/voltage", batteryVoltage);
    publishIntMQTT("/battery", batteryLevel);
    publishIntMQTT("/freeMem", ESP.getFreeHeap());
    publishIntMQTT("/maxAllocHeap", ESP.getMaxAllocHeap());
    publishIntMQTT("/loopMaxMs", loopMaxMsMQTT);
    loopMaxMsMQTT = 0;
    publishIntMQTT("/wifiRSSI", getWiFiRSSIForStatus());
    publishStrMQTT("/IP", WiFi.localIP().toString());
    publishStrMQTT("/MAC", WiFi.macAddress());
    publishStrMQTT("/hostname", hostName);
    publishStrMQTT("/status", sensorDataLost ? "No sensor data" : "OK");
}

// Home Assistant shows "None" as unknown, instead of the last value
void publishMeasurementMQTT(const char *topic, bool valid, const String &value) {
    publishStrMQTT(topic, valid ? value : String("None"));
}

// Only the measurements of the sensors detected
void publishMeasurementsMQTT() {
    if (!isOnlyParticles()) publishMeasurementMQTT("/co2", !sensorDataLost, String(co2));
    if (hasClimate()) {
        publishMeasurementMQTT("/temp", !sensorDataLost, String(temp, 2));
        publishMeasurementMQTT("/humi", !sensorDataLost, String(hum, 2));
    }
    if (hasParticleSensor()) {
        const bool valid = areParticlesValid();
        if (hasPM1()) publishMeasurementMQTT("/pm1", valid, String(pm1));
        publishMeasurementMQTT("/pm25", valid, String(pm25));
        if (hasPM4()) publishMeasurementMQTT("/pm4", valid, String(pm4));
        if (hasPM10()) publishMeasurementMQTT("/pm10", valid, String(pm10));
    }
}

// validReadings = false: send only the system data (no new sensor reading)
void publishMQTT(bool forcePublish = false, bool validReadings = true) {
#ifdef SUPPORT_MQTT
    if (activeMQTT && !troubledMQTT && !troubledWIFI && (WiFi.status() == WL_CONNECTED) && mqttClient.connected()) {
        if (!espClient.canSend()) return;  // Previous data not delivered yet, try again with the next reading
        // 0: first time, or the sensor data has just been lost or recovered
        const bool skipThresholds = forcePublish || !validReadings || (lastTimeMQTTPublished == 0);
        if (!skipThresholds && !passesThresholds(MQTT_SEND)) return;
        if ((forcePublish) || ((millis() - lastTimeMQTTPublished >= timeBetweenMQTTPublish * 1000) || (millis() - lastTimeMQTTPublished >= timeToKeepAliveMQTT * 1000) || (lastTimeMQTTPublished == 0))) {
            if (validReadings || sensorDataLost) {
                publishMeasurementsMQTT();
                if (!isOnlyParticles()) publishMQTTAlarms();
            }
            publishMQTTSystemData();
            lastTimeMQTTPublished = millis();
        }
    }
#endif
}

// Sends the outcome of the last calibration once. If it cannot be sent now, it is tried again on the
// next loop() or, in low power mode, on the next wake that connects to the broker
void publishCalibrationResultMQTT() {
#ifdef SUPPORT_MQTT
    if (!activeMQTT) calResultMQTTPending = false;  // Do not send an old outcome if MQTT is enabled later
    if (!calResultMQTTPending || !mqttClient.connected() || !espClient.canSend()) return;
    char payload[96];
    snprintf(payload, sizeof(payload), "{\"result\":\"%s\",\"targetPpm\":%u,\"failReason\":\"%s\"}",
             getCalResultText(), deepSleepData.calTargetPpm, getCalFailReasonText());
    if (!mqttClient.publish((rootTopic + "/calibration/complete").c_str(), payload)) return;
    calResultMQTTPending = false;
    Serial.printf("-->[MQTT] Calibration result sent: %s\n", payload);
#endif
}

void mqttClientLoop() {
#ifdef SUPPORT_MQTT
    if (isDownloadingBLE) return;
    if (troubledMQTT && (millis() - timeTroubledMQTT >= timeToRetryTroubledMQTT * 1000)) {
        troubledMQTT = false;
        timeTroubledMQTT = 0;
    }

    if (activeMQTT && !troubledMQTT && !troubledWIFI && (WiFi.status() == WL_CONNECTED)) {
        mqttReconnect();
        if (mqttClient.connected()) {
            mqttClient.loop();
        }
    }

    if (activeMQTT && !mqttDiscoverySent && !troubledMQTT && !troubledWIFI && (WiFi.status() == WL_CONNECTED) && mqttClient.connected()) {
        publishMQTTDiscovery(0);
    }
    publishCalibrationResultMQTT();
#endif
}

#endif  // CO2_Gadget_MQTT_h
