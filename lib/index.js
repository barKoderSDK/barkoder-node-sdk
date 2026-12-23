/**
 * Barkoder SDK Node.js Wrapper
 * 
 * High-level JavaScript interface for the Barkoder barcode scanning SDK.
 * This module provides a similar API to the Python implementation.
 * 
 * @version 1.7.6
 * @author barKoder
 */

const BarkoderNative = require('../build/Release/barkoder');
const constants = require('./constants');

/**
 * Main BarkoderSDK class
 */
class BarkoderSDK {
    /**
     * Constants for decoder types, speeds, etc.
     */
    static constants = constants;
    /**
     * Get the SDK library version
     * @returns {string} SDK version string
     */
    static getVersion() {
        return BarkoderNative.getVersion();
    }

    /**
     * Initialize the SDK with a license key
     * @param {string} licenseKey - Valid Barkoder license key
     * @returns {string} Initialization result message
     */
    static initialize(licenseKey) {
        if (typeof licenseKey !== 'string') {
            throw new Error('License key must be a string');
        }
        return BarkoderNative.initialize(licenseKey);
    }

    /**
     * Check if the SDK is initialized
     * @returns {boolean} True if initialized, false otherwise
     */
    static isInitialized() {
        return BarkoderNative.isInitialized();
    }

    /**
     * Load configuration from a JSON file
     * @param {string} configPath - Path to config.json file
     * @returns {Object} Configuration object
     */
    static loadConfig(configPath = './config.json') {
        const fs = require('fs');
        try {
            const configData = fs.readFileSync(configPath, 'utf8');
            return JSON.parse(configData);
        } catch (error) {
            throw new Error(`Failed to load config from ${configPath}: ${error.message}`);
        }
    }

    /**
     * Initialize SDK using configuration file
     * @param {string} configPath - Path to config.json file (default: './config.json')
     * @returns {Object} Object with status and config
     */
    static initializeFromConfig(configPath = './config.json') {
        const config = this.loadConfig(configPath);
        
        if (!config.license_key) {
            throw new Error('No license_key found in configuration file');
        }

        // Set the process title so the SDK can read it (similar to Python's setproctitle)
        if (config.app_name) {
            process.title = config.app_name;
        }

        const result = this.initialize(config.license_key);
        
        return {
            status: result,
            config: config,
            success: result.startsWith('SUCCESS:')
        };
    }

    /**
     * Set which decoders are enabled for scanning
     * @param {Array<number>} decoders - Array of decoder type constants
     * @returns {string} Result message
     */
    static setEnabledDecoders(decoders) {
        if (!Array.isArray(decoders)) {
            throw new Error('Decoders must be an array');
        }
        return BarkoderNative.setEnabledDecoders(decoders);
    }

    /**
     * Set the decoding speed
     * @param {number} speed - Speed constant (Fast=0, Normal=1, Slow=2, Rigorous=3)
     * @returns {string} Result message
     */
    static setDecodingSpeed(speed) {
        if (typeof speed !== 'number') {
            throw new Error('Speed must be a number');
        }
        return BarkoderNative.setDecodingSpeed(speed);
    }

    /**
     * Set the region of interest for scanning
     * @param {number} left - Left coordinate (0-100)
     * @param {number} top - Top coordinate (0-100) 
     * @param {number} width - Width (0-100)
     * @param {number} height - Height (0-100)
     * @returns {string} Result message
     */
    static setRegionOfInterest(left, top, width, height) {
        if (typeof left !== 'number' || typeof top !== 'number' || 
            typeof width !== 'number' || typeof height !== 'number') {
            throw new Error('All ROI parameters must be numbers');
        }
        return BarkoderNative.setRegionOfInterest(left, top, width, height);
    }

    /**
     * Decode barcode from image buffer
     * @param {Buffer} imageBuffer - Buffer containing grayscale image data
     * @param {number} width - Image width in pixels
     * @param {number} height - Image height in pixels
     * @returns {Object} Decoded barcode result(s) as JSON object
     */
    static decodeImage(imageBuffer, width, height) {
        if (!Buffer.isBuffer(imageBuffer)) {
            throw new Error('First parameter must be a Buffer');
        }
        if (typeof width !== 'number' || typeof height !== 'number') {
            throw new Error('Width and height must be numbers');
        }
        
        const resultJson = BarkoderNative.decodeImage(imageBuffer, width, height);
        
        try {
            return JSON.parse(resultJson);
        } catch (error) {
            throw new Error('Failed to parse decode result: ' + error.message);
        }
    }

    /**
     * Helper method to enable only specific decoder types
     * @param {Array<string>} decoderNames - Array of decoder names (e.g., ['QR', 'PDF417'])
     * @returns {string} Result message
     */
    static enableDecoders(decoderNames) {
        if (!Array.isArray(decoderNames)) {
            throw new Error('Decoder names must be an array');
        }

        const decoderValues = decoderNames.map(name => {
            if (!(name in this.constants.Decoders)) {
                throw new Error(`Unknown decoder: ${name}`);
            }
            return this.constants.Decoders[name];
        });

        return this.setEnabledDecoders(decoderValues);
    }

    // ------------------------------------------------------------ 1.7.6: the library's settings, as the Python SDK has them

    /** @private A whole number, or an error naming the argument */
    static _int(value, name) {
        if (!Number.isInteger(value)) throw new Error(`${name} must be a whole number`);
        return value;
    }

    /**
     * Set how many barcodes decodeImage returns from one picture (1 to 200; initialize sets 1)
     * @param {number} count
     * @returns {string} Result message
     */
    static setMaximumResultsCount(count) {
        return BarkoderNative.setMaximumResultsCount(this._int(count, 'count'));
    }

    /** @returns {number} How many barcodes decodeImage returns from one picture */
    static getMaximumResultsCount() {
        return BarkoderNative.getMaximumResultsCount();
    }

    /** @returns {number} The decoding speed (constants.DecodingSpeed) */
    static getDecodingSpeed() {
        return BarkoderNative.getDecodingSpeed();
    }

    /** @returns {{left: number, top: number, width: number, height: number}} The region of interest, in percent */
    static getRegionOfInterest() {
        return BarkoderNative.getRegionOfInterest();
    }

    /**
     * Set the length range of a barcode type (0, 0 gives the type's own default)
     * @param {number} decoder - constants.Decoders value
     * @param {number} minimumLength
     * @param {number} maximumLength
     * @returns {string} Result message
     */
    static setLengthRange(decoder, minimumLength, maximumLength) {
        return BarkoderNative.setLengthRange(this._int(decoder, 'decoder'), this._int(minimumLength, 'minimumLength'), this._int(maximumLength, 'maximumLength'));
    }

    /**
     * @param {number} decoder - constants.Decoders value
     * @returns {{minimum: number, maximum: number}} The length range of a barcode type
     */
    static getLengthRange(decoder) {
        return BarkoderNative.getLengthRange(this._int(decoder, 'decoder'));
    }

    /**
     * Set a barcode type's own setting: constants.SettingType checksumType (Code 39, Code 11, MSI, the 2 of 5 types),
     * expandToUPCA (UPC-E, UPC-E1), dpmMode (QR, Micro QR, Data Matrix) or multiPartMerge (QR)
     * @param {number} decoder - constants.Decoders value
     * @param {number} settingType - constants.SettingType value
     * @param {number} value - e.g. constants.MsiChecksumType value, or 0 / 1
     * @returns {string} Result message
     */
    static setSpecificConfig(decoder, settingType, value) {
        return BarkoderNative.setSpecificConfig(this._int(decoder, 'decoder'), this._int(settingType, 'settingType'), this._int(value, 'value'));
    }

    /** @param {number} type - constants.Code11ChecksumType value */
    static setCode11ChecksumType(type) {
        return this.setSpecificConfig(constants.Decoders.Code11, constants.SettingType.checksumType, type);
    }

    /** @param {number} type - constants.Code39ChecksumType value */
    static setCode39ChecksumType(type) {
        return this.setSpecificConfig(constants.Decoders.Code39, constants.SettingType.checksumType, type);
    }

    /** @param {number} type - constants.MsiChecksumType value */
    static setMsiChecksumType(type) {
        return this.setSpecificConfig(constants.Decoders.Msi, constants.SettingType.checksumType, type);
    }

    /** @param {boolean} enabled - DPM (Direct Part Marking) mode for Data Matrix */
    static setDatamatrixDpmModeEnabled(enabled) {
        return this.setSpecificConfig(constants.Decoders.Datamatrix, constants.SettingType.dpmMode, enabled ? 1 : 0);
    }

    /** @param {number} value - constants.UpcEanDeblur value */
    static setUpcEanDeblur(value) {
        return BarkoderNative.setUpcEanDeblur(this._int(value, 'value'));
    }

    static getUpcEanDeblur() {
        return BarkoderNative.getUpcEanDeblur();
    }

    /** @param {number} value - constants.Formatting value */
    static setFormatting(value) {
        return BarkoderNative.setFormatting(this._int(value, 'value'));
    }

    static getFormatting() {
        return BarkoderNative.getFormatting();
    }

    /** @param {number} ms - the same barcode is not returned again for this long (0 = off) */
    static setDuplicatesDelayMs(ms) {
        return BarkoderNative.setDuplicatesDelayMs(this._int(ms, 'ms'));
    }

    static getDuplicatesDelayMs() {
        return BarkoderNative.getDuplicatesDelayMs();
    }

    /** @param {number} value - constants.EnableMisshaped1D value */
    static setEnableMisshaped1D(value) {
        return BarkoderNative.setEnableMisshaped1D(this._int(value, 'value'));
    }

    static getEnableMisshaped1D() {
        return BarkoderNative.getEnableMisshaped1D();
    }

    /** @param {number} value - constants.EnableVINRestrictions value */
    static setEnableVINRestrictions(value) {
        return BarkoderNative.setEnableVINRestrictions(this._int(value, 'value'));
    }

    static getEnableVINRestrictions() {
        return BarkoderNative.getEnableVINRestrictions();
    }

    /** @param {number} value - constants.MulticodeCachingEnabled value */
    static setMulticodeCachingEnabled(value) {
        return BarkoderNative.setMulticodeCachingEnabled(this._int(value, 'value'));
    }

    static getMulticodeCachingEnabled() {
        return BarkoderNative.getMulticodeCachingEnabled();
    }

    /** @param {number} ms - how long cached results are kept */
    static setMulticodeCachingDuration(ms) {
        return BarkoderNative.setMulticodeCachingDuration(this._int(ms, 'ms'));
    }

    static getMulticodeCachingDuration() {
        return BarkoderNative.getMulticodeCachingDuration();
    }

    /** @returns {Object<string, string>} What the library says about the license key (keyStatus, isValid, ...) */
    static getLicenseInfo() {
        return BarkoderNative.getLicenseInfo();
    }

    /**
     * @param {number} decoder - constants.Decoders value
     * @returns {boolean} Whether the license key reads this barcode type unmasked
     */
    static isBarcodeTypeLicensed(decoder) {
        return BarkoderNative.isBarcodeTypeLicensed(this._int(decoder, 'decoder'));
    }

    /**
     * Set a custom option of the decoder (see the docs' Custom options page)
     * @param {string} name
     * @param {number} value
     * @returns {string} Result message
     */
    static setCustomOption(name, value) {
        if (typeof name !== 'string') throw new Error('Option name must be a string');
        return BarkoderNative.setCustomOption(name, this._int(value, 'value'));
    }

    /** @param {string} name @returns {number} */
    static getCustomOption(name) {
        if (typeof name !== 'string') throw new Error('Option name must be a string');
        return BarkoderNative.getCustomOption(name);
    }

    /** Set a custom option for every config, before initialize where it must (see the docs' Custom options page) */
    static setCustomOptionGlobal(name, value) {
        if (typeof name !== 'string') throw new Error('Option name must be a string');
        return BarkoderNative.setCustomOptionGlobal(name, this._int(value, 'value'));
    }
}

// Export the main class
module.exports = BarkoderSDK;