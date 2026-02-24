#pragma once
#include <memory>
#include <string>

namespace Utils {

class IData {
public:
    virtual ~IData() {}
    virtual std::string toString() const = 0;
};

using IDataPtr = std::shared_ptr<IData>;

}
