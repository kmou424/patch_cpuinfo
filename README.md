# patch_cpuinfo

Linux x86/x86_64 kernel module that patches `cpuinfo_x86.x86_model_id` across all possible CPUs — either automatically on load (via a built-in default baked at DKMS install time or the `model_name=` module parameter) and/or dynamically at runtime via `/sys/kernel/patch_cpuinfo/model_name`.

## DKMS Installation

Requires `dkms` and the matching `linux-headers-$(uname -r)` package.

Interactive (prompts for an optional built-in CPU model name and boot auto-load via `/etc/modules-load.d/patch_cpuinfo.conf`):

```bash
./install.sh
```

Non-interactive:

```bash
./install.sh --model-name "Intel(R) Core(TM) i9-13900T" --autoload
```

Because `default_model_name.h` is stored inside `/usr/src/patch_cpuinfo-1.0.0/`, future DKMS rebuilds across kernel upgrades automatically preserve the baked-in default.

Uninstall (removes DKMS registration across all kernels, `/usr/src/patch_cpuinfo-1.0.0`, and `/etc/modules-load.d/patch_cpuinfo.conf`):

```bash
./uninstall.sh
```

## Runtime Override & Module Parameter

Even with a built-in default, you can override it at module load time or at runtime:

```bash
# Override on load
sudo modprobe patch_cpuinfo model_name="Intel(R) Core(TM) i9-13900T"

# Override or inspect at runtime
echo "Intel(R) Core(TM) i9-13900T" | sudo tee /sys/kernel/patch_cpuinfo/model_name
cat /sys/kernel/patch_cpuinfo/model_name
```

## Manual Build

```bash
make KVER="$(uname -r)"
```

## NixOS Flake

A NixOS module (`nixosModules.patch-cpuinfo`) is included in `flake.nix`.
