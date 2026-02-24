#pragma once

namespace Utils {

enum class PublishMode {
    Sync,
    AsyncQueue,
    ZmqInproc,
    ZmqIpc,
    ZmqTcp
};

}
