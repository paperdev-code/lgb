# Looking Glass Bridge for Wayland

Based on work done in [this repository](https://github.com/RagingDragon678/looking-glass-bridge-wayland/tree/7d4ea583495f72bd7b20be5818b5097ed5218997).

A few changes:

* Nix based install
* Use of `patchelf` to remove unneeded dependencies, and removes some included `.so` files during install.
* Ensures the window has a name (`LookingGlassBridge`) that can be referred to by compositor rules.
* Turns sentry into a stub library to reduce runtime dependencies further.
* Very minimal stub for EDID discovery.

## Usage

This is designed around Nix, there's a `package` and `hjemModule`.

You can try it out with `nix run github:paperdev-code/lgb`

## Legal

This project does not redistribute or modify any binary files, it does however download them at runtime.
For this reason the package itself is marked `unfree` as it relies on closed source software.

This is licensed MIT. This license does not cover the Looking Glass Bridge itself.

<sub>Looking Glass and Looking Glass Bridge are trademarks of Looking Glass Factory Inc.
This project is unofficial and is not affiliated with, endorsed by, or sponsored by
Looking Glass Factory Inc. All other trademarks are the property of their respective owners.</sub>
