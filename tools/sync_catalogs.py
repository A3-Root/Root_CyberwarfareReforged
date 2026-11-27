"""Writes the overrides of the vanilla inventory catalogs (Configs/EntityCatalog/<faction>/...) from the AER
overrides plus the Cyber Warfare items (an addon's override replaces the one of its dependency).
Run again after AER changes its catalogs, then tools/register_resources.sh.
Usage: python tools/sync_catalogs.py"""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
AER = pathlib.Path("G:/Games/Arma 3/# Git/Advanced-Equipment-Reforged")
ITEMS = ["Prefabs/ROOT_RCW/Items/ROOT_RCW_GpsTracker.et", "Prefabs/ROOT_RCW/Items/ROOT_RCW_Rubberducky.et"]
END = "   }\n  }\n }\n}"

entry = """    SCR_EntityCatalogInventoryItem {
     m_sEntityPrefab "{?}%s"
     m_aEntityDataList {
      SCR_ArsenalItem {
       m_eItemType EQUIPMENT
       m_iSupplyCost 0
      }
     }
    }
"""
for src in (AER / "Configs/EntityCatalog").rglob("*.conf"):
    rel = src.relative_to(AER)
    text = src.read_text().replace("\r\n", "\n")
    i = text.rindex(END)
    add = "".join(entry % p for p in ITEMS)
    dst = ROOT / rel
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_text(text[:i] + add + text[i:], newline="\n")
    meta = src.with_name(src.name + ".meta")
    if meta.exists():
        (dst.with_name(dst.name + ".meta")).write_text(meta.read_text(), newline="\n")
    print(rel)
