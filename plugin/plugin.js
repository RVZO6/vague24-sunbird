// @description Square server icons, avatars, presence badges and speaking rings, for Vague24. The parts of system24's unrounding a theme can't reach.
// @version 1.1.0
// @author Vague24
// @platform macos-arm64
// @permissions native
// @restart true

// Built from square.c on this Mac and saved in Sunbird's native folder under
// its hash, so there is nothing to download. Sunbird checks the hash, and the
// address is never reached unless that file is missing.
phoenix.native
   ?.load("https://localhost/vague24-squares.dylib", "@@SHA@@")
   .catch((err) => console.error("square icons are off:", String(err)));
