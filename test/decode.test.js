#!/usr/bin/env node

/**
 * Decoding with a license key (BARKODER_LICENSE_KEY): every setting of 1.7.6 set and read back, the settings a barcode
 * type does not have refused, the license info, the corners of a result, and one or two barcodes from a picture that has
 * two. Without the key it says so and passes (npm test runs it).
 */

const BarkoderSDK = require('../lib/index');
const assert = require('assert');
const fs = require('fs');
const path = require('path');

const key = process.env.BARKODER_LICENSE_KEY;
if (!key) {
    console.log('⏭  decode tests skipped: set BARKODER_LICENSE_KEY to run them');
    process.exit(0);
}

let passed = 0;
let failed = 0;
function test(name, fn) {
    try {
        fn();
        console.log(`✅ ${name}`);
        passed++;
    } catch (error) {
        console.log(`❌ ${name}: ${error.message}`);
        failed++;
    }
}

/** A 24-bit BMP as grayscale pixels, one byte each (as examples/decode-image.js reads it) */
function grayscale(file) {
    const b = fs.readFileSync(file);
    const offset = b.readUInt32LE(10);
    const width = b.readUInt32LE(18);
    const height = b.readUInt32LE(22);
    const stride = Math.ceil(width * 3 / 4) * 4;
    const out = Buffer.alloc(width * height);
    for (let y = 0; y < height; y++) {
        for (let x = 0; x < width; x++) {
            const i = offset + (height - 1 - y) * stride + x * 3;
            out[y * width + x] = Math.round(0.114 * b[i] + 0.587 * b[i + 1] + 0.299 * b[i + 2]);
        }
    }
    return { pixels: out, width, height };
}

const ok = (s) => assert(typeof s === 'string' && s.startsWith('SUCCESS:'), s);
const refused = (s) => assert(typeof s === 'string' && s.startsWith('ERROR:'), s);
const { Decoders, SettingType, DecodingSpeed } = BarkoderSDK.constants;

test('initialize with the key', () => ok(BarkoderSDK.initialize(key)));

test('The license info and a licensed type', () => {
    const info = BarkoderSDK.getLicenseInfo();
    assert(typeof info === 'object' && Object.keys(info).length > 0, 'license info should have fields');
    assert(BarkoderSDK.isBarcodeTypeLicensed(Decoders.QR) === true, 'QR should be licensed');
});

test('Each setting is set and read back', () => {
    ok(BarkoderSDK.setDecodingSpeed(DecodingSpeed.Slow));
    assert.strictEqual(BarkoderSDK.getDecodingSpeed(), DecodingSpeed.Slow);
    ok(BarkoderSDK.setMaximumResultsCount(5));
    assert.strictEqual(BarkoderSDK.getMaximumResultsCount(), 5);
    ok(BarkoderSDK.setUpcEanDeblur(1));
    assert.strictEqual(BarkoderSDK.getUpcEanDeblur(), 1);
    ok(BarkoderSDK.setFormatting(BarkoderSDK.constants.Formatting.GS1));
    assert.strictEqual(BarkoderSDK.getFormatting(), 2);
    ok(BarkoderSDK.setDuplicatesDelayMs(500));
    assert.strictEqual(BarkoderSDK.getDuplicatesDelayMs(), 500);
    ok(BarkoderSDK.setEnableMisshaped1D(1));
    assert.strictEqual(BarkoderSDK.getEnableMisshaped1D(), 1);
    ok(BarkoderSDK.setEnableVINRestrictions(1));
    assert.strictEqual(BarkoderSDK.getEnableVINRestrictions(), 1);
    ok(BarkoderSDK.setMulticodeCachingEnabled(1));
    assert.strictEqual(BarkoderSDK.getMulticodeCachingEnabled(), 1);
    ok(BarkoderSDK.setMulticodeCachingDuration(1000));
    assert.strictEqual(BarkoderSDK.getMulticodeCachingDuration(), 1000);
    ok(BarkoderSDK.setRegionOfInterest(10, 20, 50, 60));
    assert.deepStrictEqual(BarkoderSDK.getRegionOfInterest(), { left: 10, top: 20, width: 50, height: 60 });
    ok(BarkoderSDK.setLengthRange(Decoders.Code128, 4, 20));
    assert.deepStrictEqual(BarkoderSDK.getLengthRange(Decoders.Code128), { minimum: 4, maximum: 20 });
});

test('Settings out of range are refused', () => {
    refused(BarkoderSDK.setMaximumResultsCount(0));
    refused(BarkoderSDK.setFormatting(9));
    refused(BarkoderSDK.setUpcEanDeblur(3));
    refused(BarkoderSDK.setLengthRange(Decoders.Code128, 20, 4));
});

test('setSpecificConfig: the settings each type has, and refuses the others', () => {
    ok(BarkoderSDK.setMsiChecksumType(BarkoderSDK.constants.MsiChecksumType.mod1010));
    ok(BarkoderSDK.setCode11ChecksumType(BarkoderSDK.constants.Code11ChecksumType.double));
    ok(BarkoderSDK.setCode39ChecksumType(BarkoderSDK.constants.Code39ChecksumType.enabled));
    ok(BarkoderSDK.setSpecificConfig(Decoders.Interleaved25, SettingType.checksumType, BarkoderSDK.constants.Code25ChecksumType.enabled));
    ok(BarkoderSDK.setSpecificConfig(Decoders.UpcE, SettingType.expandToUPCA, 1));
    ok(BarkoderSDK.setSpecificConfig(Decoders.QR, SettingType.multiPartMerge, 1));
    ok(BarkoderSDK.setSpecificConfig(Decoders.QRMicro, SettingType.dpmMode, 1));
    ok(BarkoderSDK.setDatamatrixDpmModeEnabled(true));
    refused(BarkoderSDK.setSpecificConfig(Decoders.Code128, SettingType.checksumType, 1));   // Code 128 has no checksum type
    refused(BarkoderSDK.setSpecificConfig(Decoders.QR, SettingType.expandToUPCA, 1));
    refused(BarkoderSDK.setSpecificConfig(Decoders.Msi, SettingType.checksumType, 7));          // MSI goes to 6
});

test('Custom options: an unknown name is refused', () => {
    refused(BarkoderSDK.setCustomOption('no_such_option_here', 1));
});

// back to plain settings for the pictures
function plain(maxResults) {
    BarkoderSDK.initialize(key);
    BarkoderSDK.setRegionOfInterest(0, 0, 100, 100);
    BarkoderSDK.setDecodingSpeed(DecodingSpeed.Normal);
    BarkoderSDK.setFormatting(0);
    BarkoderSDK.enableDecoders(['QR', 'Ean13']);
    ok(BarkoderSDK.setMaximumResultsCount(maxResults));
}

test('A result has its four corners', () => {
    plain(1);
    const img = grayscale(path.join(__dirname, '../examples/qr.bmp'));
    const r = BarkoderSDK.decodeImage(img.pixels, img.width, img.height);
    assert.strictEqual(r.resultsCount, 1);
    assert.strictEqual(r.textualData, 'http://www.barkoder.com');
    for (const p of ['p1', 'p2', 'p3', 'p4']) {
        assert(r.location && typeof r.location[p].x === 'number' && typeof r.location[p].y === 'number', 'location.' + p);
        assert(r.location[p].x > 0 && r.location[p].x < img.width && r.location[p].y > 0 && r.location[p].y < img.height, p + ' inside the picture');
    }
});

test('Two barcodes in a picture: one with the maximum at 1, both with 2', () => {
    const img = grayscale(path.join(__dirname, 'two-codes.bmp'));
    plain(1);
    const one = BarkoderSDK.decodeImage(img.pixels, img.width, img.height);
    assert.strictEqual(one.resultsCount, 1, 'one result');
    plain(2);
    const two = BarkoderSDK.decodeImage(img.pixels, img.width, img.height);
    assert.strictEqual(two.resultsCount, 2, 'two results');
    assert(Array.isArray(two.results) && two.results.length === 2, 'results[] holds both');
    const types = two.results.map((r) => r.barcodeTypeName).sort();
    assert.deepStrictEqual(types, ['EAN-13', 'QR'], 'an EAN-13 and a QR code (got ' + types.join(', ') + ')');
    for (const r of two.results) assert(r.location && r.location.p1, 'each has its corners');
});

console.log(`\n📊 Decode tests: ${passed} passed, ${failed} failed`);
process.exit(failed ? 1 : 0);
