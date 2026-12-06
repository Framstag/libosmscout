# nlohmann_json (vendored)

Single-header copy of [JSON for Modern C++](https://github.com/nlohmann/json),
version 3.12.0, licensed under the MIT license (see the SPDX header in the files).

It is only the fallback: both build systems look for a system installation of
`nlohmann_json` first and use these headers only when none is found.
The headers are included as `<nlohmann/json.hpp>` and `<nlohmann/json_fwd.hpp>`,
the same way as the system package provides them.
