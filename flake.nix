{
  description = "Minimal Looking Glass Bridge for Wayland";

  inputs.nixpkgs.url = "nixpkgs";

  outputs =
    { nixpkgs, self, ... }:
    let
      system = "x86_64-linux";

      pkgs = import nixpkgs {
        inherit system;
        config.allowUnfree = true;
      };
    in
    {
      hjemModules.default = {
        packages = [ self.packages.${system}.looking-glass-bridge ];
      };

      packages.${system} = {
        default = self.packages.${system}.looking-glass-bridge;
        looking-glass-bridge = pkgs.callPackage ./. { };
      };

      formatter.${system} = pkgs.nixfmt-tree;
    };
}
