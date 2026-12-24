{
  autoPatchelfHook,
  fetchurl,
  glib,
  gtk3,
  lib,
  libayatana-appindicator,
  libusb1,
  libX11,
  libXrandr,
  makeWrapper,
  stdenv,
  wrapGAppsHook3,
}:
let
  fs = lib.fileset;

  # vendor files we skip: our sentry replacement is shims.so, the runtime
  # headers are only for library consumers, and the rest are unreferenced.
  unusedFiles = [
    "libavdevice.so.58"
    "libcrypto.so.3"
    "libsentry.so"
    "libssl.so.3"
    "runtime"
  ];

  shim = stdenv.mkDerivation {
    name = "looking-glass-bridge-shim";

    src = fs.toSource {
      root = ./.;
      fileset = fs.unions [
        ./sentry-shim.c
        ./edid-shim.c
        ./window-shim.c
      ];
    };

    buildInputs = [
      libX11
      libXrandr
    ];

    buildPhase = ''
      $CC -shared -fPIC -Wl,-soname,shims.so \
        -o shims.so sentry-shim.c edid-shim.c window-shim.c -lX11 -lXrandr
    '';

    installPhase = ''
      install -Dm644 shims.so "$out/lib/shims.so"
    '';
  };
in
stdenv.mkDerivation (finalAttrs: {
  pname = "looking-glass-bridge";
  version = "2.6.3";

  src = fetchurl {
    url = "https://dhtk4bwj5r21z.cloudfront.net/HoloPlayService/PublicLinks/${finalAttrs.version}/LookingGlassBridge-${finalAttrs.version}-Ubuntu.sh";
    hash = "sha256-znX9ycg/sgQOju82d7qH4Yv5NS/rqMWACXZvJo6Kp78=";
  };

  # the .sh is a CPack self-extracting archive; find the gunzip expression.
  unpackPhase = ''
    runHook preUnpack
    mkdir unpacked

    payload_line=$(sed -n 's/.*tail .* +\([0-9][0-9]*\) .*| gunzip.*/\1/p' "$src" | head -n 1)
    if [ -z "$payload_line" ]; then
      echo "could not determine Looking Glass Bridge payload offset" >&2
      exit 1
    fi

    tail -n +"$payload_line" "$src" | gunzip | tar xf - -C unpacked
    runHook postUnpack
  '';

  sourceRoot = "unpacked";

  nativeBuildInputs = [
    autoPatchelfHook
    makeWrapper
    wrapGAppsHook3
  ];

  buildInputs = [
    gtk3
    libayatana-appindicator
    libusb1
  ];

  installPhase = ''
    runHook preInstall

    appDir="$out/libexec/looking-glass-bridge"
    mkdir -p "$appDir" "$out/bin"
    ls | grep -v -x -F ${lib.concatMapStringsSep " " (x: "-e ${x}") unusedFiles} \
      | xargs cp -a -t "$appDir/"
    cp -a "${shim}/lib/shims.so" "$appDir/shims.so"

    # remove some (according to the clanker) unused library loads.
    # this doesn't remove transitive dependencies.
    # note: the shims.so replaces libsentry,
    # but this also happens to provide priority for the xrandr shims!
    for bin in LookingGlassBridge libbridge_inproc.so; do
      patchelf \
        --replace-needed libsentry.so shims.so \
        --remove-needed libavdevice.so.58 \
        --remove-needed libasound.so.2 \
        --remove-needed libssl.so.3 \
        --remove-needed libcrypto.so.3 \
        --remove-needed libGLU.so.1 \
        "$appDir/$bin"
    done

    # desktop entry and necessary icon links
    install -Dm644 ${./looking-glass-bridge.desktop} \
      "$out/share/applications/looking-glass-bridge.desktop"
    mkdir -p "$out/share/icons/hicolor/22x22/apps" \
      "$out/share/icons/hicolor/44x44/apps"
    ln -s ../../../../../libexec/looking-glass-bridge/assets/linux_icons/hicolor/22x22/apps/penrose.png \
      "$out/share/icons/hicolor/22x22/apps/looking-glass-bridge.png"
    ln -s ../../../../../libexec/looking-glass-bridge/assets/linux_icons/hicolor/44x44/apps/penrose.png \
      "$out/share/icons/hicolor/44x44/apps/looking-glass-bridge.png"

    runHook postInstall
  '';

  # note: the bridge's instance check counts processes named `LookingGlassBridge`
  # `wrapGAppsHook3` would rename the real binary to `.LookingGlassBridge-wrapped`,
  # so we manually perform the equivalent wrapping through makeWrapper.
  dontWrapGApps = true;

  # note: the bridge spawns `gsettings` for text scaling, so add glib's bin to
  # PATH for it.
  postFixup = ''
    makeWrapper "$out/libexec/looking-glass-bridge/LookingGlassBridge" \
      "$out/bin/LookingGlassBridge" "''${gappsWrapperArgs[@]}" \
      --prefix PATH : ${lib.getBin glib}/bin
  '';

  meta.license = lib.licenses.unfree;
  meta.mainProgram = "LookingGlassBridge";
  meta.sourceProvenance = [ lib.sourceTypes.binaryNativeCode ];
})
