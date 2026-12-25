"""Map the git revisions in Cargo.lock to the distfiles extracted by cargo.mk."""
import json
from pathlib import Path
import sys
import tomllib

lock, vendor, work = map(Path, sys.argv[1:])
config = ['[source.crates-io]', 'replace-with = "local"', '[source.local]',
          f'directory = {json.dumps(str(vendor))}']
seen = set()
for package in tomllib.loads(lock.read_text())["package"]:
    source = package.get("source", "")
    if not source.startswith("git+"):
        continue
    url = source[4:].split("?")[0]
    revision = source.split("#")[1]
    repo = url.removesuffix(".git").split("/")[-1]
    root = work / f"{repo}-{revision}"
    if source not in seen:
        seen.add(source)
        config.extend([f'[source."{repo}"]', f'git = "{url}"',
                       f'rev = "{revision}"', 'replace-with = "local"'])
    name = package["name"]
    manifests = [root / "Cargo.toml"] if repo == "rusty_v8" else root.rglob("Cargo.toml")
    for manifest in manifests:
        text = manifest.read_text()
        if tomllib.loads(text).get("package", {}).get("name") != name:
            continue
        # Cargo discovers a workspace relative to the vendor symlink.
        if manifest.parent != root and repo != "rules_rust":
            workspace = root / "src" if repo == "mxc" else root
            if "\nworkspace =" not in text.split("[package]", 1)[1].split("[", 1)[0]:
                manifest.write_text(text.replace("[package]", "[package]\nworkspace = "
                                    + json.dumps(str(workspace)), 1))
        (manifest.parent / ".cargo-checksum.json").write_text('{"files":{},"package":null}')
        link = vendor / ("git-" + name)
        if not link.is_symlink():
            link.symlink_to(manifest.parent)
        break
    else:
        raise ValueError(f"missing package {name} in {root}")
(work / ".cargo").mkdir(exist_ok=True)
(work / ".cargo/config.toml").write_text("\n".join(config) + "\n")
