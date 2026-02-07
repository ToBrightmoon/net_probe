#pragma once

namespace net_probe
{
    enum class ErrorCode : int
    {
        kOk = 0,
        kConfigLoadFailed,
        kConfigInvalid,
        kNetworkRequestFailed,
        kNetworkTimeout,
        kParseFailed,
        kNoUrlAvailable,
        kInvalidParam,
        kTimerError,
        kProbeFailed,
    };

    inline const char *errorCodeToString(ErrorCode ec)
    {
        switch (ec)
        {
            case ErrorCode::kOk: return "Ok";
            case ErrorCode::kConfigLoadFailed: return "ConfigLoadFailed";
            case ErrorCode::kConfigInvalid: return "ConfigInvalid";
            case ErrorCode::kNetworkRequestFailed: return "NetworkRequestFailed";
            case ErrorCode::kNetworkTimeout: return "NetworkTimeout";
            case ErrorCode::kParseFailed: return "ParseFailed";
            case ErrorCode::kNoUrlAvailable: return "NoUrlAvailable";
            case ErrorCode::kInvalidParam: return "InvalidParam";
            case ErrorCode::kTimerError: return "TimerError";
            case ErrorCode::kProbeFailed: return "ProbeFailed";
            default: return "Unknown";
        }
    }
} // namespace net_probe
