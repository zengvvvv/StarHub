#include "datatypes/DataTypes.h"
#include <iostream>
#include <cassert>
#include <vector>

// Define a custom data type inheriting from IData to verify extensibility
class CustomMessage : public Utils::IData {
public:
    std::string message;
    std::vector<double> values;
    
    CustomMessage(const std::string& msg, const std::vector<double>& vals) 
        : message(msg), values(vals) {}

    std::string encode() override {
        return shine_serial_encode();
    }
    
    bool decode(const std::string& data) override {
        return shine_serial_decode(data);
    }
    
    SHINE_SERIAL(CustomMessage, message, values)
};

void test_sensor_data() {
    std::cout << "Running SensorData tests..." << std::endl;
    Utils::SensorData sensor1(101, 23.5, "2023-10-27 10:00:00");
    std::string data = sensor1.encode();
    std::cout << "Serialized: " << data.size() << " bytes" << std::endl;

    Utils::SensorData sensor2;
    bool ret = sensor2.decode(data);
    assert(ret);
    std::cout << "Deserialized: " << sensor2.sensorId << ", " << sensor2.value << ", " << sensor2.timestamp << std::endl;
    
    assert(sensor1.sensorId == sensor2.sensorId);
    assert(sensor1.value == sensor2.value);
    assert(sensor1.timestamp == sensor2.timestamp);
    std::cout << "SensorData tests passed." << std::endl;
}

void test_control_command() {
    std::cout << "Running ControlCommand tests..." << std::endl;
    Utils::ControlCommand cmd1("START", {1, 2, 3});
    std::string cmdData = cmd1.encode();
    
    Utils::ControlCommand cmd2;
    bool cmdRet = cmd2.decode(cmdData);
    assert(cmdRet);
    std::cout << "Command: " << cmd2.command << ", params size: " << cmd2.params.size() << std::endl;
    assert(cmd1.command == cmd2.command);
    assert(cmd1.params == cmd2.params);
    
    // Test empty vector and string
    Utils::ControlCommand emptyCmd("", {});
    std::string emptyData = emptyCmd.encode();
    Utils::ControlCommand emptyCmdDecoded;
    assert(emptyCmdDecoded.decode(emptyData));
    assert(emptyCmdDecoded.command == "");
    assert(emptyCmdDecoded.params.empty());
    std::cout << "ControlCommand tests passed." << std::endl;
}

void test_custom_message() {
    std::cout << "Running CustomMessage tests..." << std::endl;
    CustomMessage msg1("Test", {1.1, 2.2, 3.3});
    std::string data = msg1.encode();
    
    CustomMessage msg2;
    bool ret = msg2.decode(data);
    assert(ret);
    assert(msg1.message == msg2.message);
    assert(msg1.values == msg2.values);
    std::cout << "CustomMessage tests passed." << std::endl;
}

int main() {
    test_sensor_data();
    test_control_command();
    test_custom_message();

    std::cout << "All verification tests passed!" << std::endl;
    return 0;
}
