"""Re-export shared Blender 4.0 geometry & .bmesh export utilities from scripts/blender_utils.py."""
import sys
from pathlib import Path

_SCRIPTS_DIR = str(Path(__file__).resolve().parents[3] / "scripts")
if _SCRIPTS_DIR not in sys.path:
    sys.path.insert(0, _SCRIPTS_DIR)

from blender_utils import (  # noqa: E402, F401
    append_box,
    append_cyl,
    append_swept_tube,
    assign_mat,
    bisect_cutaway,
    clear_scene,
    create_lathe_object,
    export_bmesh,
    finalize_bm,
    make_mat,
    set_smooth_weighted,
)
