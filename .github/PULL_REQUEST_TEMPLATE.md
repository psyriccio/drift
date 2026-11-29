# Pull request

## Summary

What does this change, and why?

## Related issue

Closes #…

## Verification

List the checks you ran. Delete the lines that do not apply.

- [ ] `npm run build`
- [ ] `npm test`
- [ ] `npm run check:artifact`
- [ ] `npm run check:licenses`
- [ ] `npm run check:rust:fmt`
- [ ] `npm run check:rust:check`
- [ ] `npm run check:rust:clippy`
- [ ] `cmake -S tests/host -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build-host && ctest --test-dir build-host --output-on-failure`
- [ ] `python -m platformio run -d firmware -e esp32s3`
- [ ] `python -m platformio run -d firmware -e esp32c3`
- [ ] Tested on hardware (describe the board, DAC and firmware version)

## Checklist

- [ ] The change is licensed under Apache-2.0, as described in `CONTRIBUTING.md`.
- [ ] Protocol, Scene schema and parameter identifiers stay stable, or the break is documented and versioned.
- [ ] New behaviour has a regression test, or the pull request explains why a test is not practical.
- [ ] `THIRD_PARTY_NOTICES.md` is regenerated if a dependency changed.
- [ ] No build output, release binary, keystore, signing key or personal data is committed.
- [ ] README or other documentation is updated when behaviour or commands change.
