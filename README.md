# barKoder Node.js SDK

Read barcodes from images in Node.js on Linux. The package wraps the barKoder barcode library in a native addon,
with TypeScript types, and reads 39 barcode types: QR, Data Matrix, PDF417, Aztec, the 1D codes, GS1 DataBar and the
postal codes.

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
    } else if (result.resultsCount === 1) {
        console.log(`${result.barcodeTypeName}: ${result.textualData}`);
    } else {
        result.results.forEach((r) => console.log(`${r.barcodeTypeName}: ${r.textualData}`));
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

`decodeImage` returns an object:

| Field | When | Meaning |
| --- | --- | --- |
| `resultsCount` | always | How many barcodes were read: 0, 1 or more |
| `barcodeTypeName`, `textualData` | 0 or 1 result | The barcode type and its text (empty strings with no result) |
| `results` | 2 or more results | One object per barcode, each with `barcodeTypeName`, `textualData` and its extras |

Extra fields that the library returns for a barcode (for example `character_set`) are added next to
`barcodeTypeName` and `textualData`.

## API

Every call except `getVersion`, `isInitialized`, `loadConfig`, `initializeFromConfig` and `decodeImage` returns a
string that starts with `SUCCESS:` or `ERROR:`. Decoder settings need `initialize` first.

| Call | What it does |
| --- | --- |
| `getVersion()` | The barKoder library's version |
| `initialize(licenseKey)` | Sets the license key |
| `isInitialized()` | Whether the SDK is initialized (true or false) |
| `loadConfig(path = './config.json')` | Reads a JSON config file |
| `initializeFromConfig(path = './config.json')` | Reads the file and sets its `license_key`; returns `{ status, config, success }` |
| `enableDecoders(names)` | Turns on these barcode types by name (`['QR', 'Code128']`); every other type is off |
| `setEnabledDecoders(values)` | The same with the numbers from `constants.Decoders` |
| `setDecodingSpeed(speed)` | `constants.DecodingSpeed`: `Fast` 0, `Normal` 1, `Slow` 2, `Rigorous` 3 (the most thorough) |
| `setRegionOfInterest(left, top, width, height)` | Reads only this part of the picture, in percent of its size (`0, 0, 100, 100` = all of it) |
| `decodeImage(buffer, width, height)` | Reads the barcodes in a grayscale picture (see Results) |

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

`npm test` runs the basic tests and [examples/decode-image.js](examples/decode-image.js); the example needs a
license key in `config.json`.

## Support

- **Documentation:** [the barKoder Linux SDK](https://barkoder.com/docs/v1/linux-sdk-installation), which this
  package is built on
- **Questions:** [contact the barKoder team](https://barkoder.com/request-quote)
- **Issues:** [GitHub Issues](https://github.com/barKoderSDK/barkoder-node-sdk/issues)

## License

The Node.js wrapper code in this repository is under the ISC license (see [LICENSE](LICENSE)). The barKoder library
it links is proprietary and needs a barKoder license key.
