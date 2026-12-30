# The .acecursor pack, version 1

An uncompressed ZIP with `manifest.json` and PNG frames named `frames/<name>.png`. Any other file name, compression, or encryption makes AceCursor refuse the pack, so a pack can't carry a program.

```json
{
  "format": "acecursor-pack",
  "formatVersion": 1,
  "name": "Night Owl",
  "author": "Sam",
  "packVersion": 1,
  "basedOn": "ink",
  "settings": { "speed": 1 },
  "roles": {
    "normal": {
      "width": 64, "height": 64, "hotspot": [8, 6],
      "frames": [ { "file": "frames/normal-0.png", "ms": 50 } ]
    }
  }
}
```

- **Roles:** `normal help working busy precision text pen unavailable size-ns size-we size-nwse size-nesw move link alternate location person`. Missing roles come from the built-in set in `basedOn`.
- **Limits:** 2048 px a side, 600 frames a role, 48 million pixels in all, 64 MB a file, 1 MB of manifest.
- **Reserved:** `settings` takes numbers only and is stored but not applied yet. Characters, behavior states and effects aren't part of version 1.
- A reader must refuse a higher `formatVersion` and ignore unknown keys.
