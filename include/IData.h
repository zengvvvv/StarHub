#pragma once
#include <memory>
#include <string>

namespace Utils {

class IData {
public:
    virtual ~IData() {}
    virtual std::string encode() = 0;
    virtual bool decode(const std::string& data) = 0;
};

using IDataPtr = std::shared_ptr<IData>;

}
