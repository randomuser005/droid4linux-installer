#include "components.h"
int main()
{
    return !(packageCommand({"linuxmint", "ubuntu", "debian"}).contains("qemu-system-gui") &&
             packageCommand({"cachyos", "arch"}).contains("qemu-desktop") &&
             packageCommand({"fedora"}).contains("qemu-ui-sdl") &&
             packageCommand({"nixos"}).contains("nixpkgs#qemu") && packageCommand({"unknown"}).isEmpty());
}
