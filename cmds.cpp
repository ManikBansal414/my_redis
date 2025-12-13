#include "cmds.h"
#include "redisstore.h"

std::unordered_map<std::string, redis_func_type> cmd_map = {
    {"ping",    redis_ping},
    {"echo",    redis_echo},
    {"set",     redis_set},
    {"get",     redis_get},};


redis_func_type get_redis_func(const std::string& cmd_name) {

    auto it = cmd_map.find(cmd_name);
    if (it != nullptr) {
        return it->second;
    }
    // Should not reach here
    throw RedisServerError(cmd_name + " not found!");
}


cmd_ret_type redis_ping(const std::vector<std::string>& req) {

    if (req.size() == 0 || req[0] != "ping") {
        throw RedisServerError("Bad input");
    }

    if (req.size() > 2) {
        return std::make_unique<redis::Error>
        ("ERR wrong number of arguments for 'ping' command");
    }
    if (req.size() == 1) {
        // no arguments provided, return simple string
        return std::make_unique<redis::SimpleString>("PONG");
    }

    // return a bulk string of the argument if any
    return std::make_unique<redis::BulkString>(req[1]);
}

cmd_ret_type redis_echo(const std::vector<std::string>& req) {

    if (req.size() == 0 || req[0] != "echo") {
        throw RedisServerError("Bad input");
    }

    if (req.size() != 2) {
        return std::make_unique<redis::Error>
        ("ERR wrong number of arguments for 'echo' command");
    }
    return std::make_unique<redis::SimpleString>(req[1]);
}


cmd_ret_type redis_set(const std::vector<std::string>& req) {

    if (req.size() == 0 || req[0] != "set") {
        throw RedisServerError("Bad input");
    }

    if (req.size() < 3) {
        return std::make_unique<redis::Error>("ERR syntax error");
    }

    RedisStore::getInstance().set(req[1], req[2]);
    return std::make_unique<redis::SimpleString>("OK");
}

cmd_ret_type redis_get(const std::vector<std::string>& req) {

    if (req.size() == 0 || req[0] != "get") {
        throw RedisServerError("Bad input");
    }

    if (req.size() != 2) {
        return std::make_unique<redis::Error>
        ("ERR wrong number of arguments for 'get' command");
    }
    std::string output;
    bool found = RedisStore::getInstance().get(req[1], output);

    if (!found) {
        return std::make_unique<redis::NullString>();
    }
    return std::make_unique<redis::SimpleString>(output);
}