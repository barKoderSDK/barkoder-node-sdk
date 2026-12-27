# barKoder Node.js SDK

Read barcodes from images in Node.js on Linux. The package wraps the barKoder barcode library in a native addon,
with TypeScript types, and reads 39 barcode types: QR, Data Matrix, PDF417, Aztec, the 1D codes, GS1 DataBar and the
postal codes. Version 1.7.7 carries barKoder library 1.7.5.33 and exposes the library's settings: several barcodes
per picture, the corners of each barcode, length ranges, checksum and DPM settings, formatting, the license's details
and custom options.

[![npm version](https://badge.fury.io/js/%40barkoder%2Fbarcode-nodejs-scanner.svg)](https://www.npmjs.com/package/@barkoder/barcode-nodejs-scanner)

## Requirements

- **Node.js 22 or later** (22, 24 and 26 are the supported LTS lines)
- **Linux** on x86_64 or arm64
- **A C++ compiler, make and Python 3**, for node-gyp to build the addon when the package installs
- **libcurl development headers**: the library calls barKoder's license server
- **A barKoder license key**: a free trial key comes from [barkoder.com/trial](https://barkoder.com/trial); for a
  production key, [ask for a quote](https://barkoder.com/request-quote)

Install the system packages first:

```bash
# Ubuntu / Debian
sudo apt-get install build-essential python3 libcurl4-openssl-dev

# Amazon Linux, RHEL, Fedora
sudo dnf install gcc-c++ make python3 libcurl-devel
```

## Installation

```bash
npm install @barkoder/barcode-nodejs-scanner
```

The addon is compiled during the install. If you change the Node.js version later, run `npm rebuild`.

## Quick start

`decodeImage` takes the picture as raw 8-bit grayscale pixels, one byte per pixel. Any image library that can give
you those works; this example uses [sharp](https://www.npmjs.com/package/sharp) (`npm install sharp`):

```javascript
const BarkoderSDK = require('@barkoder/barcode-nodejs-scanner');
const sharp = require('sharp');

async function main() {
    // Keep the key out of your code, for example in an environment variable
    const status = BarkoderSDK.initialize(process.env.BARKODER_LICENSE_KEY);
    if (status.startsWith('ERROR:')) throw new Error(status);

    BarkoderSDK.enableDecoders(['QR', 'Datamatrix', 'Code128', 'Ean13']);
    BarkoderSDK.setDecodingSpeed(BarkoderSDK.constants.DecodingSpeed.Normal);

    // The picture as grayscale pixels
    const { data, info } = await sharp('barcode.png').grayscale().raw().toBuffer({ resolveWithObject: true });

    const result = BarkoderSDK.decodeImage(data, info.width, info.height);
    if (result.resultsCount === 0) {
        console.log('No barcode found');
    } else {
        console.log(`${result.barcodeTypeName}: ${result.textualData}`);
    }
}

main();
```

Without an image library, [examples/decode-image.js](examples/decode-image.js) reads a 24-bit BMP file and turns it
into grayscale by hand.

## The license key

Pass the key to `initialize`, or keep it in a JSON file and use `initializeFromConfig`:

```bash
cp node_modules/@barkoder/barcode-nodejs-scanner/config.template.json ./config.json
```

```json
{
  "app_name": "my-barcode-app",
  "license_key": "YOUR_LICENSE_KEY_HERE"
}
```

```javascript
const init = BarkoderSDK.initializeFromConfig('./config.json');
if (!init.success) throw new Error(init.status);
```

`initializeFromConfig` sets the process title to `app_name` before it sets the key. Don't commit a real key to
version control.

## Results

`initialize` sets the decoder to return at most one barcode per picture, at `Normal` speed. `decodeImage` returns an
object:

| Field | Meaning |
| --- | --- |
| `resultsCount` | How many barcodes were read (0 when none) |
| `barcodeTypeName` | The barcode's type (an empty string with no result) |
| `textualData` | The barcode's text (an empty string with no result) |
| `location` | The barcode's four corners in the picture, in pixels: `{ p1: { x, y }, p2, p3, p4 }` |

Extra fields that the library returns for a barcode (for example `character_set`) are added next to
`barcodeTypeName` and `textualData`.

To read several barcodes from one picture, raise the maximum first:

```javascript
BarkoderSDK.setMaximumResultsCount(10);

const result = BarkoderSDK.decodeImage(data, info.width, info.height);
if (result.resultsCount > 1) {
    for (const barcode of result.results) {
        console.log(barcode.barcodeTypeName, barcode.textualData, barcode.location.p1);
    }
}
```

With two or more barcodes, each one is in `results`, with the same fields; the top-level fields describe a single
result only.

## API

Calls that change a setting return a string that starts with `SUCCESS:` or `ERROR:` (a value out of range is refused
with `ERROR:`). Getters return the value, and throw before `initialize`. Decoder settings need `initialize` first.

**Start and read**

| Call | What it does |
| --- | --- |
| `getVersion()` | The barKoder library's version |
| `initialize(licenseKey)` | Sets the license key |
| `isInitialized()` | Whether the SDK is initialized (true or false) |
| `loadConfig(path = './config.json')` | Reads a JSON config file |
| `initializeFromConfig(path = './config.json')` | Reads the file and sets its `license_key`; returns `{ status, config, success }` |
| `decodeImage(buffer, width, height)` | Reads the barcodes in a grayscale picture (see Results) |

**Barcode types**

| Call | What it does |
| --- | --- |
| `enableDecoders(names)` | Turns on these barcode types by name (`['QR', 'Code128']`); every other type is off |
| `setEnabledDecoders(values)` | The same with the numbers from `constants.Decoders` |
| `setLengthRange(decoder, min, max)` / `getLengthRange(decoder)` | The length range of a 1D type (`0, 0` = the type's default); the getter returns `{ minimum, maximum }` |
| `setSpecificConfig(decoder, settingType, value)` | A setting of one barcode type, see below |
| `setCode11ChecksumType(type)` | `constants.Code11ChecksumType`: `disabled`, `single`, `double` |
| `setCode39ChecksumType(type)` | `constants.Code39ChecksumType`: `disabled`, `enabled` |
| `setMsiChecksumType(type)` | `constants.MsiChecksumType`: `disabled`, `mod10`, `mod11`, `mod1010`, `mod1110`, `mod11IBM`, `mod1110IBM` |
| `setDatamatrixDpmModeEnabled(enabled)` | DPM (Direct Part Marking) mode for Data Matrix |

`setSpecificConfig` takes a `constants.SettingType`:

| Setting type | Barcode types | Values |
| --- | --- | --- |
| `checksumType` | `Code39`, `Code11`, `Msi`, and `Code25`, `Interleaved25`, `IATA25`, `Matrix25`, `Datalogic25`, `COOP25` | The type's checksum constants (`constants.Code25ChecksumType` for the 2 of 5 types) |
| `expandToUPCA` | `UpcE`, `UpcE1` | 0 or 1 |
| `dpmMode` | `Datamatrix`, `QR`, `QRMicro` | 0 or 1 |
| `multiPartMerge` | `QR` | 0 or 1: joins a QR code split into parts |

Any other combination is refused with `ERROR:`.

**Decoder settings** (each has a getter of the same name, `getMaximumResultsCount()` and so on)

| Call | What it does |
| --- | --- |
| `setDecodingSpeed(speed)` | `constants.DecodingSpeed`: `Fast` 0, `Normal` 1, `Slow` 2, `Rigorous` 3 (the most thorough) |
| `setRegionOfInterest(left, top, width, height)` | Reads only this part of the picture, in percent of its size (`0, 0, 100, 100` = all of it); the getter returns `{ left, top, width, height }` |
| `setMaximumResultsCount(count)` | How many barcodes one picture returns, 1 to 200 |
| `setFormatting(value)` | `constants.Formatting`: `Disabled`, `Automatic`, `GS1`, `AAMVA`, `SADL`, `BCBP` |
| `setUpcEanDeblur(value)` | 0 or 1: reads blurred UPC and EAN codes better |
| `setEnableMisshaped1D(value)` | 0 or 1: reads bent or distorted 1D codes better |
| `setEnableVINRestrictions(value)` | 0 or 1: accepts only valid VINs (Vehicle Identification Numbers) |
| `setDuplicatesDelayMs(ms)` | The same barcode is not returned again for this long (0 = off) |
| `setMulticodeCachingEnabled(value)` / `setMulticodeCachingDuration(ms)` | Keeps results of earlier pictures for this long, for several barcodes in a stream of pictures |

**License and custom options**

| Call | What it does |
| --- | --- |
| `getLicenseInfo()` | What the library says about the key: `{ keyStatus, isValid, keyExpirationDate, licenseIdentifier, ... }` |
| `isBarcodeTypeLicensed(decoder)` | Whether the key reads this type unmasked (true or false) |
| `setCustomOption(name, value)` / `getCustomOption(name)` | A [custom option](https://barkoder.com/docs/v1/custom-options-of-the-native-decoder-library) of the decoder; an unknown name is refused with `ERROR:` |
| `setCustomOptionGlobal(name, value)` | A custom option for every decoder config |

TypeScript types come with the package:

```typescript
import BarkoderSDK, { BarcodeResult, DecoderName } from '@barkoder/barcode-nodejs-scanner';

const decoders: DecoderName[] = ['QR', 'PDF417'];
BarkoderSDK.enableDecoders(decoders);
const result: BarcodeResult = BarkoderSDK.decodeImage(buffer, width, height);
```

## Barcode types

The names `enableDecoders` takes:

| Kind | Names |
| --- | --- |
| 2D | `QR`, `QRMicro`, `Datamatrix`, `PDF417`, `PDF417Micro`, `Aztec`, `AztecCompact`, `Dotcode`, `MaxiCode` |
| 1D | `Code128`, `Code93`, `Code39`, `Code32`, `Codabar`, `Code11`, `Msi`, `Telepen` |
| UPC and EAN | `UpcA`, `UpcE`, `UpcE1`, `Ean13`, `Ean8` |
| 2 of 5 | `Code25`, `Interleaved25`, `ITF14`, `IATA25`, `Matrix25`, `Datalogic25`, `COOP25` |
| GS1 DataBar | `Databar14`, `DatabarLimited`, `DatabarExpanded` |
| Postal | `PostalIMB`, `Postnet`, `Planet`, `AustralianPost`, `RoyalMail`, `KIX`, `JapanesePost` |

## Tips

- Turn on only the barcode types you need: the decoder is faster.
- Use the region of interest when the barcode is always in the same part of the picture.
- `Normal` speed suits most pictures; `Slow` and `Rigorous` read damaged or small codes better, more slowly.
- A sharp, evenly lit picture reads best.

## Troubleshooting

**`initialize` returns `ERROR: ...`**
- Check that the key is complete and has not expired.
- The server must reach the internet for the license check.

**`Cannot find module '../build/Release/barkoder'`**
- The addon was not built. Install the system packages above, then run `npm rebuild`.

**No barcode found**
- Pass grayscale pixels, one byte per pixel, with the picture's real width and height.
- Check that the barcode's type is enabled.
- Try `Slow` or `Rigorous` speed.

## Building from source

```bash
git clone https://github.com/barKoderSDK/barkoder-node-sdk.git
cd barkoder-node-sdk
npm install
npm test
```

Building from a clone uses the node-gyp in devDependencies, which needs Node.js 22.22 or later, or 24.15 or later.
(Installing the package from npm uses npm's own node-gyp and works on any Node.js 22.)

`npm test` runs the basic tests, [examples/decode-image.js](examples/decode-image.js), which needs a license key in
`config.json`, and [test/decode.test.js](test/decode.test.js), which reads the key from `BARKODER_LICENSE_KEY` and is
skipped without it:

```bash
BARKODER_LICENSE_KEY=your-key npm run test:decode
```

## Support

- **Documentation:** [Node.js SDK docs](https://barkoder.com/docs/v1/nodejs): installation and the API reference
- **Questions:** [contact the barKoder team](https://barkoder.com/request-quote)
- **Issues:** [GitHub Issues](https://github.com/barKoderSDK/barkoder-node-sdk/issues)

## License

This package, with the barKoder library it contains, is proprietary software of barKoder OOD, licensed under the
[barKoder End User License Agreement](https://barkoder.com/eula). See [LICENSE.txt](LICENSE.txt), which also lists the
open-source components in the library. You need a barKoder license key to use it;
[a trial key is free](https://barkoder.com/trial).
