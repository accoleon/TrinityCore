"""The navmesh height of a map point, for the generators that port spawns (dev-tools/nav-links' reader)."""
import sys

from wowroot import REPO

# A ported z this close to the navmesh is kept; one farther off, up to MAX_YD, is moved onto it.
KEEP_YD = 1.5
MAX_YD = 6.0


class NavHeight:
    def __init__(self, map_id, mmaps=None):
        sys.path.insert(0, str(REPO / "dev-tools/nav-links"))
        from navlinks import mesh
        self.mod = mesh
        self.mesh = mesh.MapMesh(str(mmaps or REPO / "data/mmaps"), map_id)

    def height(self, x, y, z):
        """The height of the navmesh layer at (x, y) nearest z, or None where the mesh has no polygon."""
        hit = self.mesh.anchor((x, y, z), tolerance=1e9, z_known=True)
        if hit is None:
            return None
        tile = self.mesh.tile(hit.tile.x, hit.tile.y)
        pts = [tile.verts[i] for i in tile.polys[hit.poly_index][0]]
        rc = self.mod.world_to_recast((x, y, z))
        h = self.mod._surface_height(rc[0], rc[2], pts)
        return h if h is not None else sum(p[1] for p in pts) / len(pts)

    def ground(self, x, y, z):
        """(z text to write or None to drop the spawn, the reason when it is not the given z)."""
        h = self.height(float(x), float(y), float(z))
        if h is None:
            return None, f"dropped: no navmesh at {x} {y}"
        d = h - float(z)
        if abs(d) <= KEEP_YD:
            return z, ""
        if abs(d) > MAX_YD:
            return None, f"dropped: z {z} is {abs(d):.1f} yd off the navmesh"
        return f"{h:.2f}", f"z {z} -> {h:.2f} (navmesh)"
