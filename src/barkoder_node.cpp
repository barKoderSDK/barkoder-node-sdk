#include <napi.h>
#include <iostream>
#include <string>
#include <vector>
#include "Barkoder.hpp"
#include "Config.hpp"
#include "json/cJSON.h"

using namespace NSBarkoder;

// External function from the SDK
extern void SetDeviceInfo(std::string& appName, std::string& operatingSystem, std::string& operatingSystemVersion, std::string& manufacturerName, std::string& deviceName, std::string& deviceId);

// Global config pointer (similar to Python implementation)
Config *config = nullptr;

/** The barcode's four corners on the picture, in pixels: "location": { p1: {x, y}, ... p4 } (as the Web SDK gives them). */
static void AddLocation(cJSON* obj, const BaseResult& r) {
    cJSON* loc = cJSON_CreateObject();
    for (int i = 0; i < 4; i++) {
        cJSON* p = cJSON_CreateObject();
        cJSON_AddNumberToObject(p, "x", r.location[i].x);
        cJSON_AddNumberToObject(p, "y", r.location[i].y);
        cJSON_AddItemToObject(loc, ("p" + std::to_string(i + 1)).c_str(), p);
    }
    cJSON_AddItemToObject(obj, "location", loc);
}

/**
 * Get the SDK library version
 */
Napi::String GetVersion(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    
    try {
        std::string version = Barkoder::GetLibVersion();
        return Napi::String::New(env, version);
    } catch (const std::exception& e) {
        Napi::TypeError::New(env, e.what()).ThrowAsJavaScriptException();
        return Napi::String::New(env, "");
    }
}

/**
 * Initialize the SDK with license key
 * Similar to init_config() in cpython.cpp:53
 */
Napi::String Initialize(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    
    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(env, "License key string expected").ThrowAsJavaScriptException();
        return Napi::String::New(env, "ERROR: License key string expected");
    }
    
    std::string licenseKey = info[0].As<Napi::String>().Utf8Value();
    
    try {
        auto response = Config::InitializeWithLicenseKey(licenseKey);
        
        std::string message = response.Message();
        
        if (response.GetResult() == ConfigResponse::Result::Error) {
            return Napi::String::New(env, "ERROR: " + message);
        }
        
        // Store global config
        config = response.GetConfig();
        
        // Set default configurations (similar to Python implementation)
        Config::SetGlobalOption(BKGlobalOption_SetMaximumThreads, 1);
        Config::SetGlobalOption(BKGlobalOption_UseGPU, 0);
        
        config->decodingSpeed = NSBarkoder::DecodingSpeed::Normal;
        config->maximumResultsCount = 1;
        
        return Napi::String::New(env, "SUCCESS: " + message);
        
    } catch (const std::exception& e) {
        std::string error = "Exception during initialization: " + std::string(e.what());
        return Napi::String::New(env, "ERROR: " + error);
    }
}

/**
 * Check if SDK is initialized
 */
Napi::Boolean IsInitialized(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    return Napi::Boolean::New(env, config != nullptr);
}

/**
 * Set which decoders are enabled for scanning
 * @param decodersArray - Array of decoder type integers
 */
Napi::String SetEnabledDecoders(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    
    if (!config) {
        return Napi::String::New(env, "ERROR: SDK not initialized");
    }
    
    if (info.Length() < 1 || !info[0].IsArray()) {
        return Napi::String::New(env, "ERROR: Array of decoder types expected");
    }
    
    try {
        Napi::Array decodersArray = info[0].As<Napi::Array>();
        std::vector<DecoderType> enabledDecoders;
        
        for (uint32_t i = 0; i < decodersArray.Length(); i++) {
            Napi::Value element = decodersArray[i];
            if (element.IsNumber()) {
                int decoderType = element.As<Napi::Number>().Int32Value();
                enabledDecoders.push_back(static_cast<DecoderType>(decoderType));
            }
        }
        
        config->SetEnabledDecoders(enabledDecoders);
        return Napi::String::New(env, "SUCCESS: Enabled " + std::to_string(enabledDecoders.size()) + " decoders");
        
    } catch (const std::exception& e) {
        return Napi::String::New(env, "ERROR: " + std::string(e.what()));
    }
}

/**
 * Set the decoding speed
 * @param speed - Speed value (0=Fast, 1=Normal, 2=Slow, 3=Rigorous)
 */
Napi::String SetDecodingSpeed(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    
    if (!config) {
        return Napi::String::New(env, "ERROR: SDK not initialized");
    }
    
    if (info.Length() < 1 || !info[0].IsNumber()) {
        return Napi::String::New(env, "ERROR: Speed integer expected");
    }
    
    try {
        int speed = info[0].As<Napi::Number>().Int32Value();
        config->decodingSpeed = static_cast<DecodingSpeed>(speed);
        return Napi::String::New(env, "SUCCESS: Decoding speed set to " + std::to_string(speed));
        
    } catch (const std::exception& e) {
        return Napi::String::New(env, "ERROR: " + std::string(e.what()));
    }
}

/**
 * Set the region of interest for scanning
 * @param left, top, width, height - ROI coordinates (floats 0-100)
 */
Napi::String SetRegionOfInterest(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    
    if (!config) {
        return Napi::String::New(env, "ERROR: SDK not initialized");
    }
    
    if (info.Length() < 4 || !info[0].IsNumber() || !info[1].IsNumber() || 
        !info[2].IsNumber() || !info[3].IsNumber()) {
        return Napi::String::New(env, "ERROR: Four numbers expected (left, top, width, height)");
    }
    
    try {
        float left = info[0].As<Napi::Number>().FloatValue();
        float top = info[1].As<Napi::Number>().FloatValue();
        float width = info[2].As<Napi::Number>().FloatValue();
        float height = info[3].As<Napi::Number>().FloatValue();
        
        config->SetRegionOfInterest(left, top, width, height);
        
        return Napi::String::New(env, "SUCCESS: ROI set to (" + 
                                std::to_string(left) + "," + std::to_string(top) + "," +
                                std::to_string(width) + "," + std::to_string(height) + ")");
        
    } catch (const std::exception& e) {
        return Napi::String::New(env, "ERROR: " + std::string(e.what()));
    }
}

/**
 * Decode barcode from image buffer
 * @param imageBuffer - Buffer containing grayscale image data
 * @param width - Image width in pixels
 * @param height - Image height in pixels
 */
Napi::String DecodeImage(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    
    if (!config) {
        return Napi::String::New(env, "ERROR: SDK not initialized");
    }
    
    if (info.Length() < 3 || !info[0].IsBuffer() || !info[1].IsNumber() || !info[2].IsNumber()) {
        return Napi::String::New(env, "ERROR: Buffer and two numbers expected (imageBuffer, width, height)");
    }
    
    try {
        Napi::Buffer<uint8_t> buffer = info[0].As<Napi::Buffer<uint8_t>>();
        int width = info[1].As<Napi::Number>().Int32Value();
        int height = info[2].As<Napi::Number>().Int32Value();
        
        uint8_t* imageData = buffer.Data();
        size_t bufferLength = buffer.Length();
        
        // Validate buffer size
        if (bufferLength < static_cast<size_t>(width * height)) {
            return Napi::String::New(env, "ERROR: Buffer too small for specified dimensions");
        }
        
        // Decode the image
        std::vector<BaseResult> results = Barkoder::DecodeImageMemory(config, imageData, width, height);
        
        // Convert results to JSON
        int resultsCount = static_cast<int>(results.size());
        
        if (resultsCount == 0) {
            // No barcodes found
            cJSON* root = cJSON_CreateObject();
            cJSON_AddNumberToObject(root, "resultsCount", 0);
            cJSON_AddStringToObject(root, "barcodeTypeName", "");
            cJSON_AddStringToObject(root, "textualData", "");
            
            char* jsonString = cJSON_Print(root);
            std::string result(jsonString);
            
            cJSON_Delete(root);
            free(jsonString);
            
            return Napi::String::New(env, result);
        }
        else if (resultsCount == 1) {
            // Single barcode result
            cJSON* root = cJSON_CreateObject();
            cJSON_AddNumberToObject(root, "resultsCount", 1);
            cJSON_AddStringToObject(root, "barcodeTypeName", results[0].barcodeTypeName.c_str());
            cJSON_AddStringToObject(root, "textualData", results[0].textualData.c_str());
            AddLocation(root, results[0]);
            
            // Add extra data if available
            for (const auto& pair : results[0].extra) {
                cJSON_AddStringToObject(root, pair.first.c_str(), pair.second.c_str());
            }
            
            char* jsonString = cJSON_Print(root);
            std::string result(jsonString);
            
            cJSON_Delete(root);
            free(jsonString);
            
            return Napi::String::New(env, result);
        }
        else {
            // Multiple barcode results
            cJSON* root = cJSON_CreateObject();
            cJSON_AddNumberToObject(root, "resultsCount", resultsCount);
            
            cJSON* resultsArray = cJSON_CreateArray();
            
            for (int i = 0; i < resultsCount; i++) {
                cJSON* singleResult = cJSON_CreateObject();
                cJSON_AddStringToObject(singleResult, "barcodeTypeName", results[i].barcodeTypeName.c_str());
                cJSON_AddStringToObject(singleResult, "textualData", results[i].textualData.c_str());
                AddLocation(singleResult, results[i]);
                
                // Add extra data if available
                for (const auto& pair : results[i].extra) {
                    cJSON_AddStringToObject(singleResult, pair.first.c_str(), pair.second.c_str());
                }
                
                cJSON_AddItemToArray(resultsArray, singleResult);
            }
            
            cJSON_AddItemToObject(root, "results", resultsArray);
            
            char* jsonString = cJSON_Print(root);
            std::string result(jsonString);
            
            cJSON_Delete(root);
            free(jsonString);
            
            return Napi::String::New(env, result);
        }
        
    } catch (const std::exception& e) {
        return Napi::String::New(env, "ERROR: " + std::string(e.what()));
    }
}

// ---------------------------------------------------------------- 1.7.6: the library's settings, as the Python SDK has them
// Setters answer "SUCCESS: ..." or "ERROR: ..." as the calls above do; getters give the value, and throw when the SDK
// is not initialized.

static Napi::String Ok(Napi::Env env, const std::string& m) { return Napi::String::New(env, "SUCCESS: " + m); }
static Napi::String Err(Napi::Env env, const std::string& m) { return Napi::String::New(env, "ERROR: " + m); }

/** A whole number argument at position i (a fraction, NaN or another type is refused). */
static bool IntArg(const Napi::CallbackInfo& info, size_t i, int& out) {
    if (info.Length() <= i || !info[i].IsNumber()) return false;
    double d = info[i].As<Napi::Number>().DoubleValue();
    if (d != d || d < -2147483648.0 || d > 2147483647.0 || d != (double)(long long)d) return false;
    out = (int)d;
    return true;
}

/** For a getter: the SDK must be initialized, else a JavaScript error. */
static bool NeedConfig(Napi::Env env) {
    if (config) return true;
    Napi::Error::New(env, "SDK not initialized").ThrowAsJavaScriptException();
    return false;
}

/** One int setting with its range, for the calls below. */
#define BK_INT_SETTER(NAME, MIN, MAX, ASSIGN, WHAT) \
Napi::String NAME(const Napi::CallbackInfo& info) { \
    Napi::Env env = info.Env(); \
    if (!config) return Err(env, "SDK not initialized"); \
    int v; \
    if (!IntArg(info, 0, v) || v < (MIN) || v > (MAX)) return Err(env, std::string(WHAT) + " must be a whole number from " + std::to_string(MIN) + (MAX == 2147483647 ? std::string(" up") : " to " + std::to_string(MAX))); \
    ASSIGN; \
    return Ok(env, std::string(WHAT) + " set to " + std::to_string(v)); \
}

BK_INT_SETTER(SetMaximumResultsCount, 1, 200, config->maximumResultsCount = v, "Maximum results count")
BK_INT_SETTER(SetUpcEanDeblur, 0, 1, config->upcEanDeblur = v, "UPC/EAN deblur")
BK_INT_SETTER(SetFormatting, 0, 5, config->formatting = (Formatting)v, "Formatting")
BK_INT_SETTER(SetDuplicatesDelayMs, 0, 2147483647, config->duplicatesDelayMs = v, "Duplicates delay")
BK_INT_SETTER(SetEnableMisshaped1D, 0, 1, config->enableMisshaped1D = v, "Misshaped 1D")
BK_INT_SETTER(SetEnableVINRestrictions, 0, 1, config->enableVINRestrictions = v, "VIN restrictions")
BK_INT_SETTER(SetMulticodeCachingEnabled, 0, 1, Config::SetGlobalOption(BKGlobalOption_MulticodeCachingEnabled, v), "Multicode caching")
BK_INT_SETTER(SetMulticodeCachingDuration, 0, 2147483647, Config::SetGlobalOption(BKGlobalOption_MulticodeCachingDuration, v), "Multicode caching duration")

#define BK_INT_GETTER(NAME, EXPR) \
Napi::Value NAME(const Napi::CallbackInfo& info) { \
    Napi::Env env = info.Env(); \
    if (!NeedConfig(env)) return env.Undefined(); \
    return Napi::Number::New(env, (double)(EXPR)); \
}

BK_INT_GETTER(GetDecodingSpeed, (int)config->decodingSpeed)
BK_INT_GETTER(GetMaximumResultsCount, config->maximumResultsCount)
BK_INT_GETTER(GetUpcEanDeblur, config->upcEanDeblur)
BK_INT_GETTER(GetFormatting, (int)config->formatting)
BK_INT_GETTER(GetDuplicatesDelayMs, config->duplicatesDelayMs)
BK_INT_GETTER(GetEnableMisshaped1D, config->enableMisshaped1D)
BK_INT_GETTER(GetEnableVINRestrictions, config->enableVINRestrictions)
BK_INT_GETTER(GetMulticodeCachingEnabled, Config::GetGlobalOption(BKGlobalOption_MulticodeCachingEnabled))
BK_INT_GETTER(GetMulticodeCachingDuration, Config::GetGlobalOption(BKGlobalOption_MulticodeCachingDuration))

/** getRegionOfInterest(): { left, top, width, height } in percent */
Napi::Value GetRegionOfInterest(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (!NeedConfig(env)) return env.Undefined();
    float l, t, w, h;
    config->GetRegionOfInterest(l, t, w, h);
    Napi::Object o = Napi::Object::New(env);
    o.Set("left", l); o.Set("top", t); o.Set("width", w); o.Set("height", h);
    return o;
}

/** setLengthRange(decoder, minimumLength, maximumLength): 0, 0 = the type's own default */
Napi::String SetLengthRange(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (!config) return Err(env, "SDK not initialized");
    int d, mn, mx;
    if (!IntArg(info, 0, d) || !IntArg(info, 1, mn) || !IntArg(info, 2, mx)) return Err(env, "Three whole numbers expected (decoder, minimumLength, maximumLength)");
    try {
        if (config->SetLengthRange((DecoderType)d, mn, mx) != 0) return Err(env, "The length range is not set for this decoder");
    } catch (const std::exception& e) {
        return Err(env, e.what());
    }
    return Ok(env, "Length range of decoder " + std::to_string(d) + " set to " + std::to_string(mn) + "-" + std::to_string(mx));
}

/** getLengthRange(decoder): { minimum, maximum } */
Napi::Value GetLengthRange(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (!NeedConfig(env)) return env.Undefined();
    int d;
    if (!IntArg(info, 0, d)) { Napi::TypeError::New(env, "A decoder number expected").ThrowAsJavaScriptException(); return env.Undefined(); }
    Napi::Object o = Napi::Object::New(env);
    o.Set("minimum", config->GetMinimumLength((DecoderType)d));
    o.Set("maximum", config->GetMaximumLength((DecoderType)d));
    return o;
}

/**
 * setSpecificConfig(decoder, settingType, value), as the Python SDK's: settingType 0 checksumType (Code 39, Code 11,
 * MSI, the 2 of 5 types), 1 expandToUPCA (UPC-E, UPC-E1), 2 dpmMode (QR, Micro QR, Data Matrix), 3 multiPartMerge (QR).
 * A setting the decoder does not have is refused.
 */
Napi::String SetSpecificConfig(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (!config) return Err(env, "SDK not initialized");
    int d, type, v;
    if (!IntArg(info, 0, d) || !IntArg(info, 1, type) || !IntArg(info, 2, v)) return Err(env, "Three whole numbers expected (decoder, settingType, value)");
    bool done = true;
    if (type == 0) {
        if (d == 6 && v >= 0 && v <= 1) config->code39.checksumType = (decltype(config->code39)::ChecksumType)v;
        else if (d == 8 && v >= 0 && v <= 2) config->code11.checksumType = (decltype(config->code11)::ChecksumType)v;
        else if (d == 9 && v >= 0 && v <= 6) config->msi.checksumType = (decltype(config->msi)::ChecksumType)v;
        else if (v < 0 || v > 1) done = false;
        else if (d == 18) config->code25.checksumType = (Code25Config::ChecksumType)v;
        else if (d == 19) config->interleaved25.checksumType = (Code25Config::ChecksumType)v;
        else if (d == 21) config->iata25.checksumType = (Code25Config::ChecksumType)v;
        else if (d == 22) config->matrix25.checksumType = (Code25Config::ChecksumType)v;
        else if (d == 23) config->datalogic25.checksumType = (Code25Config::ChecksumType)v;
        else if (d == 24) config->coop25.checksumType = (Code25Config::ChecksumType)v;
        else done = false;
    } else if (type == 1 && (v == 0 || v == 1)) {
        if (d == 11) config->upcE.expandToUPCA = v;
        else if (d == 12) config->upcE1.expandToUPCA = v;
        else done = false;
    } else if (type == 2 && (v == 0 || v == 1)) {
        if (d == 2) config->qr.dpmMode = v;
        else if (d == 3) config->qrMicro.dpmMode = v;
        else if (d == 17) config->datamatrix.dpmMode = v;
        else done = false;
    } else if (type == 3 && (v == 0 || v == 1)) {
        if (d == 2) config->qr.multiPartMerge = v;
        else done = false;
    } else {
        done = false;
    }
    if (!done) return Err(env, "Decoder " + std::to_string(d) + " has no setting " + std::to_string(type) + " with the value " + std::to_string(v));
    return Ok(env, "Setting " + std::to_string(type) + " of decoder " + std::to_string(d) + " set to " + std::to_string(v));
}

/** getLicenseInfo(): what the library says about the license key (keyStatus, keyExpirationDate, isValid, ...) */
Napi::Value GetLicenseInfo(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    Napi::Object o = Napi::Object::New(env);
    try {
        for (const auto& kv : Config::GetLicenseInfo()) o.Set(kv.first, kv.second);
    } catch (const std::exception& e) {
        Napi::Error::New(env, e.what()).ThrowAsJavaScriptException();
        return env.Undefined();
    }
    return o;
}

/** isBarcodeTypeLicensed(decoder): whether the key reads this barcode type unmasked */
Napi::Value IsBarcodeTypeLicensed(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    int d;
    if (!IntArg(info, 0, d)) { Napi::TypeError::New(env, "A decoder number expected").ThrowAsJavaScriptException(); return env.Undefined(); }
    return Napi::Boolean::New(env, Config::IsLicensed((DecoderType)d));
}

/** setCustomOption(name, value) on the config; setCustomOptionGlobal(name, value) for every config */
Napi::String SetCustomOption(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (!config) return Err(env, "SDK not initialized");
    int v;
    if (info.Length() < 2 || !info[0].IsString() || !IntArg(info, 1, v)) return Err(env, "An option name and a whole number expected");
    std::string name = info[0].As<Napi::String>().Utf8Value();
    if (config->SetCustomOption(name, v) != 0) return Err(env, "Unknown option " + name);
    return Ok(env, "Option " + name + " set to " + std::to_string(v));
}

Napi::String SetCustomOptionGlobal(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    int v;
    if (info.Length() < 2 || !info[0].IsString() || !IntArg(info, 1, v)) return Err(env, "An option name and a whole number expected");
    std::string name = info[0].As<Napi::String>().Utf8Value();
    if (Config::SetCustomOptionGlobal(name, v) != 0) return Err(env, "Unknown option " + name);
    return Ok(env, "Global option " + name + " set to " + std::to_string(v));
}

Napi::Value GetCustomOption(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (!NeedConfig(env)) return env.Undefined();
    if (info.Length() < 1 || !info[0].IsString()) { Napi::TypeError::New(env, "An option name expected").ThrowAsJavaScriptException(); return env.Undefined(); }
    return Napi::Number::New(env, config->GetCustomOption(info[0].As<Napi::String>().Utf8Value()));
}

/**
 * Module initialization
 */
Napi::Object Init(Napi::Env env, Napi::Object exports) {
    exports.Set("getVersion", Napi::Function::New(env, GetVersion));
    exports.Set("initialize", Napi::Function::New(env, Initialize));
    exports.Set("isInitialized", Napi::Function::New(env, IsInitialized));
    exports.Set("setEnabledDecoders", Napi::Function::New(env, SetEnabledDecoders));
    exports.Set("setDecodingSpeed", Napi::Function::New(env, SetDecodingSpeed));
    exports.Set("setRegionOfInterest", Napi::Function::New(env, SetRegionOfInterest));
    exports.Set("decodeImage", Napi::Function::New(env, DecodeImage));
    // 1.7.6
    exports.Set("setMaximumResultsCount", Napi::Function::New(env, SetMaximumResultsCount));
    exports.Set("getMaximumResultsCount", Napi::Function::New(env, GetMaximumResultsCount));
    exports.Set("setUpcEanDeblur", Napi::Function::New(env, SetUpcEanDeblur));
    exports.Set("getUpcEanDeblur", Napi::Function::New(env, GetUpcEanDeblur));
    exports.Set("setFormatting", Napi::Function::New(env, SetFormatting));
    exports.Set("getFormatting", Napi::Function::New(env, GetFormatting));
    exports.Set("setDuplicatesDelayMs", Napi::Function::New(env, SetDuplicatesDelayMs));
    exports.Set("getDuplicatesDelayMs", Napi::Function::New(env, GetDuplicatesDelayMs));
    exports.Set("setEnableMisshaped1D", Napi::Function::New(env, SetEnableMisshaped1D));
    exports.Set("getEnableMisshaped1D", Napi::Function::New(env, GetEnableMisshaped1D));
    exports.Set("setEnableVINRestrictions", Napi::Function::New(env, SetEnableVINRestrictions));
    exports.Set("getEnableVINRestrictions", Napi::Function::New(env, GetEnableVINRestrictions));
    exports.Set("setMulticodeCachingEnabled", Napi::Function::New(env, SetMulticodeCachingEnabled));
    exports.Set("getMulticodeCachingEnabled", Napi::Function::New(env, GetMulticodeCachingEnabled));
    exports.Set("setMulticodeCachingDuration", Napi::Function::New(env, SetMulticodeCachingDuration));
    exports.Set("getMulticodeCachingDuration", Napi::Function::New(env, GetMulticodeCachingDuration));
    exports.Set("getDecodingSpeed", Napi::Function::New(env, GetDecodingSpeed));
    exports.Set("getRegionOfInterest", Napi::Function::New(env, GetRegionOfInterest));
    exports.Set("setLengthRange", Napi::Function::New(env, SetLengthRange));
    exports.Set("getLengthRange", Napi::Function::New(env, GetLengthRange));
    exports.Set("setSpecificConfig", Napi::Function::New(env, SetSpecificConfig));
    exports.Set("getLicenseInfo", Napi::Function::New(env, GetLicenseInfo));
    exports.Set("isBarcodeTypeLicensed", Napi::Function::New(env, IsBarcodeTypeLicensed));
    exports.Set("setCustomOption", Napi::Function::New(env, SetCustomOption));
    exports.Set("getCustomOption", Napi::Function::New(env, GetCustomOption));
    exports.Set("setCustomOptionGlobal", Napi::Function::New(env, SetCustomOptionGlobal));
    
    return exports;
}

NODE_API_MODULE(barkoder, Init)