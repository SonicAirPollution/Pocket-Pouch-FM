# Build and test

This is the 0.3.1 experimental public beta source. Use the existing Linux x86-64 compatible JieLi AC79 SDK and toolchain with JIELI_TOOLCHAIN and AC79_SDK. Native build locally used an offline Linux VM. Generated headers used in the exact build are included, and original base license files are retained.

Run `python3 reproduce.py` from the extracted source tree. No proprietary Koala source, audio or presets are included. The build is not a clean independent reproducibility attestation. For the host test, build test.c with a C compiler compatible with the supplied host platform and include paths base/include and app/build/gen. It exercises the app's public callbacks and captures actual framebuffers. Stubbed transport and persistence do not prove physical timing, CPU, USB capture or firmware round trips.




