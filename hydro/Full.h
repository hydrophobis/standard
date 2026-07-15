#pragma once

#include <winsock2.h>
#include <ws2tcpip.h>

#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <functional>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <iostream>
#include <stdexcept>
#include <memory>
#include <thread>
#include <chrono>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <optional>
#include <array>
#include <queue>
#include <future>
#include <fstream>
#include <ctime>
#include <unordered_map>
#include <utility>
#include <variant>
#ifdef HYDRO_ENABLE_SQLITE
    #include <sqlite3.h>
#endif

namespace hydro
{
    #include "async/Async.h"
    #include "cli/CommandLineParser.h"
    #include "crypto/Crypto.h"
    #ifdef HYDRO_ENABLE_SQLITE
        #include "db/Sqlite.h"
    #endif
    #include "http/Http.h"
    #include "ini/INIParser.h"
    #include "logger/Logger.h"
    #include "net/Socket.h"
    #include "serial/Serial.h"
    #include "string/StringUtils.h"
    #include "tpool/ThreadPool.h"
}