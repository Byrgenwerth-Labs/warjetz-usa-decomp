"""Which pointers point to const or volatile data.

The debug records have no mark for it: `const T *x` and `T *y` both say "pointer to T". But the compiler numbers types, and it numbers the two apart:
x is 38=*24 and y is 37=*24. Two numbers for a pointer to one and the same number mean that the qualifiers of the target differ, and nothing else gives a
second number: a typedef, a structure that is declared before it is defined, or another header does not (docs/idioms.md has the tests). `T *const x` has
the number of `T *x`.

So the users of one number are alike, and those of two numbers for one target differ. A user is a member, parameter, result, local or variable; most have
the same name in many files, which connects the files. What comes out is a list of groups with two sides each. The records can't say which side is const.
CONST and VOLATILE below do, with one user of that side and the evidence for it. A group that isn't in them stays without: `python tools/consts.py` lists
those, and --all lists every group.

What this can't show: a const where no file has both kinds. Two such entries stand in CONST on other evidence (tDraw_SetFog, tDraw_SetViewport)."""
import collections
import os
import sys

# How a user is written: STRUCT.member, FUNCTION(parameter), FUNCTION() for the result, FUNCTION:local, a variable's name, `typedef NAME`; a * behind it
# is one level further in: the T * of `T **x` is x*. Locals of one name are FUNCTION:x, FUNCTION:x#2, ... in the order of the records.
#
# The evidence, most of it from the original's instructions. "Stored through": the code writes to what the user of the other side points to, at the
# address given (at -O0 and -O2 alike, and never on both sides of a group, but for three functions with a `const void *`). "Gets": an object that stands
# in .rodata is assigned to it or passed as it, which compiles without a message only for const.
CONST = {
    # code/
    "Camera_WorldPosToTrans(pCamera)": "Camera_Init(pCamera) is stored through (141D28)",
    "S16Vect3D_Copy(src)": "S16Vect3D_Set(pVec) is stored through (144908)",
    "S20F12Vect2D_Normalize(src)": "S20F12Vect2D_Normalize(dst) is stored through (10D33C)",
    "S20F12Vect3D_Copy(src)": "Airlord_GetFlagPosition(pPos) and 50 more are stored through (1013DC)",
    "GTE_RotMatrixMulS16Vect3DYieldS20F12Vect3D(pmMatrix)": "Camera_CorrectAspectViewMatrix(pmViewMatrix) is stored through (143A88)",
    # tech/: texts and memory
    "_reent._current_locale": "the C library's own header: `const char *_current_locale`; tFile_Open(pPath) and others get texts",
    "tFile_Write(pSource)": "only read; _write_r(buf), of the same side, is `const void *` in the C library, and so are the arguments of a function for qsort",
    "t_uncompress(source)": "zlib.h: `const Bytef *source`; t_uncompress(dest) is the other side",
    "tFont_Printf(pFormatStr)": "only read; it gets pString of aRenderFontPlatform_Print, which is const",
    "tHash_GetCurrentSize(pTable)": "tHash_CleanUp(pTable) is stored through (2B6CC8)",
    "tHashTable_Find(pTable)": "tHashTable_Store:pSearch, of the other side, is stored through",
    "tSList_IsEmpty(pList)": "tSList_New(pList) is stored through (2AFC60)",
    "tDList_IsEmpty(pList)": "tDList_New(pList) is stored through (2AFBB8)",
    "aRenderMemRes_InquireTotalFree(pResAllocator)": "aRenderMemRes_End(pResAllocator) is stored through (2AD7CC)",
    # tech/3DOLibrary/math
    "tVector2FAlign128_Copy(pv1)": "tVector2FAlign128_Set(pv0) is stored through (282C74)",
    "tVector3FAlign128_Copy(pv1)": "tVector3FAlign128_Copy(pv0) is stored through (282C34)",
    "tVector4FAlign128_Copy(pv1)": "tVector4FAlign128_Copy(pv0) is stored through (282C50)",
    "tVector2FAlignDef_Copy(pv1)": "tVector2FAlignDef_Copy(pv0) is stored through (2831A0)",
    "tVector4FAlignDef_Copy(pv1)": "tVector4FAlignDef_Copy(pv0) is stored through (2831C0)",
    "tVector2X20_12AlignDef_Copy(pv1)": "tVector2X20_12AlignDef_Set(pv0) is stored through (2A02D8)",
    "tVector3X20_12AlignDef_Normalize(pv1)": "tVector3X20_12AlignDef_Normalize(pv0) is stored through (2A045C)",
    "tVector2FAlign128_Accum_VU0(pv1)": "tVector2FAlign128_Accum_VU0(pv0) is stored through (2B2684)",
    "tVector4FAlign128_Accum_VU0(pv1)": "tVector4FAlign128_Accum_VU0(pv0) is stored through (2B26A0)",
    "tMatrix33FAlign128_Transpose(pSrc)": "tMatrix33FAlign128_Transpose(pDst) is stored through (28B9E4)",
    "tMatrix34FAlign128_ApplyV(pMatC)": "only read; tMatrix34FAlign128_Copy(pDst) is the other side",
    "tMatrix34FAlign128_ApplyV(pVecB)": "only read; the result goes to pVecA, of the other side",
    "tMatrix44FAlign128_Copy(pSrc)": "tMatrix44FAlign128_Copy(pDst) is stored through (28A464)",
    "tMatrix44FAlign128_Apply(pVecB)": "tMatrix44FAlign128_Apply(pVecA) is stored through (28A964)",
    "tMatrix44FAlign128_Mul_VU0(pMatB)": "only read; the product goes to pMatA, of the other side",
    "tMatrix44FAlign128_Apply_VU0(pVecB)": "tMatrix44FAlign128_Apply_VU0(pVecA) is stored through (2C2858)",
    "tRenderMath_MakePlane(p0)": "tRenderMath_MakePlane(pPlane) is stored through (2B5520)",
    "tRenderMath_ExtractFrustumPlanes(pCameraMatrix)": "tRenderMath_ExtractFrustumPlaneMatrices(pMatrix) is stored through (2B588C)",
    # tech/3DOLibrary/render
    "tDraw_SetMaterial(pMaterial)": "gets tgMaterial_Default (.rodata); tMaterial_CreateDefault(pThis) is stored through (270F00)",
    "tDraw_SetLightGroup(pLightGroup)": "gets tgLightGroup_Default (.rodata)",
    "tDraw_SetFog(pFog)": "gets tgFog_Default (.rodata)",
    "tDraw_SetViewport(pViewport)": "gets the pOldViewport of aRenderFramePlatform_Begin, a `const void *`, as the matrices and materials of its kind are put back",
    "tDraw_SetFrameBuffer(pFrameBuffer)": "tFrameBuffer_Create(pThis) is stored through (291548)",
    "tDrawContext.pModelMatrix": "gets tgUnitMatrix44FAlign128 (.rodata); cRender_MatrixConvertGameToRenderer(pDst) is stored through (25B3D4)",
    "tLight_CalcIllumination(pThis)": "tLight_Create(pThis) is stored through (29709C)",
    "tLightGroup_CalcIllumination(pThis)": "tLightGroup_AddLight(pThis) is stored through (298578)",
    "tLightGroup.pAmbLight": "cRender_SetColorRGBFromU8(pLight), of the other side, goes on to tLight_SetColorRGB(pThis), which is stored through (2970A0)",
    "tMaterial.pTexture": "gets the pTexture of cRender_CreateTextureFromFrameBuffer, which goes to tTexture_Create(pThis) before; that is stored through (27E804)",
    "tMaterial.pPalette": "Loaders_UploadToVram:pPalette, of the other side, goes to tPalette_Create(pThis), which is stored through (27DC30)",
    "tTexture_GetDepth(pThis)": "tTexture_Create(pThis) is stored through (27E804)",
    "tPalette_GetDepth(pThis)": "tPalette_Create(pThis) is stored through (27DC30)",
    "tPalette_Swizzle16(pIn)": "tPalette_Swizzle16(pOut) is stored through (27DD08)",
    "tPalette_Swizzle32(pIn)": "tPalette_Swizzle32(pOut) is stored through (27DD98)",
    "tModel_Simple.pPosition": "gets tModel_DefaultPositionList (.rodata); tFont_Printf:pOut is stored through",
    "tModel_Simple.pNormal": "gets tModel_DefaultNormalList (.rodata); tModelInstance_Draw:pOut is stored through",
    "tModel_Simple.pMaterialIndex": "gets tModel_DefaultMaterialIndexList (.rodata)",
    "tModel_Complex.pSourcePos": "tModel_SimpleFindMinMax(pMin), of the other side, is stored through (29AC4C)",
    "tModel_Complex.pBlendWeight": "Create_Map(pos), of the other side, is stored through (1180C0)",
    "tModel_Transitional.pStrip": "only read by tModelInstance_DrawTransitional; the other side is tModel_TransitionalFixUp:pStrip, as in the groups of tModel and tModel_Complex",
    "tModelInstance_SetModel(pModel)": "gets tgModel_Default (.rodata)",
    "tModel_ComplexFindMinMax@tech/3DOLibrary/render/ee/model_t.c(pThis)": "only read; it gets the pThis of tModel_FindMinMax, which is const",
    "tModelInstance_DrawSimple@tech/3DOLibrary/render/ee/modelinstance_t.c(pModel)": "only read; it gets tModelInstance.pModel, which is const",
    "tModelInstance_Draw(pThis)": "gets tgModelInstance_Default (.rodata); tModelInstance_CreateDefault(pThis) is stored through (2B01E0)",
    "tModelInstance_ModuleState.ppMaterial": "gets &pThis->material.pMaterial of tModelInstance_Draw, whose pThis is const: `const tMaterial *const *`",
    "tModelInstance.pColor": "tFont_Printf:pOut, of the other side, is stored through",
    "tModelInstance.pTexCoord": "tFont_Printf:pOut, of the other side, is stored through",
    "_tDraw_EmitAlignedMany@tech/3DOLibrary/render/ee/draw_t.c(pPosition)": "only read; _tDraw_EmitNormalsAligned:pOut, of the other side, is stored through",
    "_tDraw_EmitAlignedMany@tech/3DOLibrary/render/ee/draw_t.c(pColor)": "only read; _tDraw_EmitWeldingAligned:pOutputColorBuf, of the other side, is stored through",
    "tVUDraw_SetLightGroup(pLP)": "only read; it is copied to pDest, of the other side",
    "tVUDraw_SetViewport(pVP)": "only read; it is copied to pDest, of the other side",
    # tech/render
    "aRenderDrawCache_Emit_I(pDrawCache)": "only read; aRenderModelPlatform_CacheCreate:pGeometryCache, of the other side, goes to _aRenderDrawCache_Construct. "
                                           "With it aRenderModel_Register matches at -O2",
    "aRenderHash_GetCurrentSize(pTable)": "aRenderHash_Init(pTable) is stored through (2B45D4)",
    "aRenderHeightField_GroupQueryBlockID(pHeightField)": "aRenderHeightField_FixUp(pHeightField) is stored through (27F250)",
    "aRenderHeightField_GetInstance(pHeightField)": "aRenderHeightField_Construct(pHeightField) is stored through (27F09C)",
    "aRenderHeightField_BuildBlockPositions:pHeight": "only read; it gets aRenderHeightField.restricted.p.pHeight, of the other side",
    "aRenderInstance_Apply(pInstancePublic)": "aRenderInstance_Construct(pInstancePublic) is stored through (2705B8)",
    "aRenderTextureGroupPlatform_Upload(pGroup)": "aRenderTextureGroupPlatform_Create(pGroup) is stored through (2B2B0C)",
    "aRenderPrimCmd_Emit(pvflVertexTexCoords)": "only read, as pvflVertex next to it; aRenderPrimCmd_Draw:pv0, of the other side, is where pv1 is copied to",
    "_tDraw_EmitSomePrimitives@tech/3DOLibrary/render/ee/draw_t.c(pColor)": "aRenderShadowVolume_FindShadowVolumeBounds(pMin), of the other side, is stored through (295B00)",
    "aRenderModel.renderModel.pBounds": "aRenderModelPlatform_Bounds(pBounds), of the other side, is filled with the bounds",
    "aRenderModelInstance_Private.pRenderModel": "gets the pRenderModel of aRenderModelInstancePlatform_Create, of the other side, and is only read",
    "aRenderModelInstancePlatform_DrawAllModels:pInstance": "agpRenderModel_CurrentInstance, of the other side, is stored through in aRenderModelInstancePlatform_Set...",
    "aRenderModelInstancePlatform_DrawAllModels:pModelInstance": "aRenderModelInstancePlatform_Destroy:pModelInstance is stored through",
    "aRenderModelInstancePlatform_DrawAllShadows:pHeightField": "spHeightField, of the other side, goes to aRenderModelInstancePlatform_BuildShadowStatic(pHeightField), which isn't const",
    "aRenderModelInstancePlatform_GetShadowLength(pVolumeObject)": "gets the pVolumeObject of aRenderModelInstancePlatform_BuildShadowStatic, of the other side, as pHeightField next to it",
    "aRenderModelInstancePlatform_SortVisibleModels(ppExtendedClipped)*": "only read, as in aRenderModelInstancePlatform_SortVisibleShadows; the other side is the pNext of a group",
    "aRenderModelInstancePlatform_SetDirLightColor(pDirMat44F)": "tMatrix44FAlign128_Copy's pSrc; pOldDirMat44F, of the other side, is its pDst",
    "aRenderModelInstance_SetDirLightColor(pDirMat44F)": "as aRenderModelInstancePlatform_SetDirLightColor, which it calls",
    "aRenderModelInstancePlatform_SetAmbientLightColor(pNewColor)": "tVector4FAlign128_Copy's pv1; pOldColor, of the other side, is its pv0",
    "aRenderModelInstance_SetAmbientLightColor(pNewColor)": "as aRenderModelInstancePlatform_SetAmbientLightColor, which it calls",
    "aRenderSoftRasterize_DrawPolygon:pVertexArrayTmp": "only read; asRenderSoftRasterize_LeftEdge, of the other side, is stored through",
    "aRenderVolume_VolumeToWorld(pVolume)": "aRenderVolume_Alloc(), of the other side, returns what it has just filled",
    "aRenderVolume_Private.pCurrentCamera": "only read; aRenderVolumeObject_Alloc(), of the other side, returns what it has just filled",
}
VOLATILE = {
    "tTIMER_REGISTERS.count": "a register of the timer; _setTimerCount's store through it stays out of the delay slot",
}


def users(unit):
    """{number of a pointer type: {its users in this file}}"""
    src, _folder, _adr, ty, _order, funcs, glob = unit
    found = collections.defaultdict(set)

    def see(node, name, depth=0):
        if node[0] == "ref":
            target = ty.t.get(node[1])
            if target and target[0] == "ptr":
                found[node[1]].add(name)
            if target and node[1] not in ty.name and depth < 9:
                see(target, name, depth + 1)
        elif node[0] == "ptr":
            see(node[1], name + "*", depth + 1)
        elif node[0] == "func":
            see(node[1], name + "()", depth + 1)
        elif node[0] in ("const", "volatile"):
            see(node[1], name, depth + 1)
        elif node[0] == "array":
            see(node[2], name, depth + 1)
        elif node[0] in ("struct", "union"):
            for member in node[2]:
                see(member[1], f"{name}.{member[0]}", depth + 1)

    for number, (_kind, name) in ty.name.items():
        if number in ty.t:
            inner = ty.t[number]
            while inner[0] == "ref" and inner[1] not in ty.name and inner[1] in ty.t and ty.t[inner[1]][0] in ("struct", "union"):
                inner = ty.t[inner[1]]
            see(inner, name if inner[0] in ("struct", "union") else "typedef " + name)
    for f in funcs + ty.left_out:
        own = f"{f.name}@{src}" if f.static and not f.header and f not in ty.left_out else f.name
        see(f.ret, own + "()")
        for name, node, _offset in f.params:
            see(node, f"{own}({name})")
        count = collections.Counter()
        for name, node, _offset in f.locals:
            count[name] += 1
            see(node, f"{own}:{name}" + (f"#{count[name]}" if count[name] > 1 else ""))
    for name, node, scope, _address in glob:
        see(node, f"{name}@{src}" if scope else name)
    return found


class Groups:
    """Users that are alike or differ: each has a side, 0 or 1, in its group"""

    def __init__(self):
        self.up, self.side, self.clashes = {}, {}, []

    def find(self, a):
        if self.up.setdefault(a, a) == a:
            return a, self.side.setdefault(a, 0)
        top, side = self.find(self.up[a])
        self.up[a], self.side[a] = top, self.side[a] ^ side
        return top, self.side[a]

    def link(self, a, b, differ, where):
        (x, i), (y, k) = self.find(a), self.find(b)
        if x != y:
            self.up[x], self.side[x] = y, i ^ k ^ differ
        elif i ^ k != differ:
            self.clashes.append((where, a, b))

    def all(self):
        out = collections.defaultdict(lambda: (set(), set()))
        for a in list(self.up):
            top, side = self.find(a)
            out[top][side].add(a)
        return out


def groups(files):
    """(Groups, {user: what it points to}) of the units"""
    g, target = Groups(), {}
    for unit in files:
        ty, kinds = unit[3], collections.defaultdict(list)
        for number, names in users(unit).items():
            first = min(names)
            for name in names:
                g.link(first, name, 0, unit[0])
                target.setdefault(name, ty.decl(ty.t[number][1]))
            kinds[ty.t[number][1]].append(first)
        for alike in kinds.values():
            if len(alike) > 2:
                raise SystemExit(f"{unit[0]}: more than two kinds of pointers to one type: {alike}")
            if len(alike) == 2:
                g.link(*alike, 1, unit[0])
    return g, target


def decide(g):
    """{user: "const" or "volatile"}, for all users of the sides that the tables name"""
    out, sides, all_groups = {}, {}, g.all()
    for word, table in (("const", CONST), ("volatile", VOLATILE)):
        for user, _why in table.items():
            if user not in g.up:
                raise SystemExit(f"consts.py: the debug info has no {user}")
            top, side = g.find(user)
            if sides.setdefault(top, (side, word)) != (side, word):
                raise SystemExit(f"consts.py: {user} is on the other side of an entry before it")
            out.update(dict.fromkeys(all_groups[top][side], word))
    return out


def mark(files):
    """Put const and volatile into the type tables: number 38 is a pointer to const T from here on, and Types.decl writes it"""
    g, _target = groups(files)
    if g.clashes:
        raise SystemExit(f"consts.py: these users are alike in one file and differ in another: {g.clashes[:5]}")
    word_of = decide(g)
    for unit in files:
        ty = unit[3]
        for number, names in users(unit).items():
            word = next((word_of[n] for n in names if n in word_of), None)
            if word:
                ty.t[number] = ("ptr", (word, ty.t[number][1]))
    return files


def main():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import compare
    import stabs
    files = list(stabs.read_units(compare.Retail().elf))
    g, target = groups(files)
    word_of, there = decide(g), set()
    for unit in files:                                       # the users that a header or a function of this project can show
        gone = {f.name for f in unit[3].left_out} - {f.name for f in unit[5]}
        if stabs.is_own(unit[1], unit[0]):
            there |= {u for names in users(unit).values() for u in names if u.replace(":", "(").split("(")[0].split("@")[0] not in gone}
    count = collections.Counter()
    for sides in sorted(g.all().values(), key=lambda s: (target[min(s[0] | s[1])], min(s[0] | s[1]))):
        if not (sides[0] and sides[1] and (sides[0] | sides[1]) & there):
            continue
        words = [next((word_of[u] for u in side if u in word_of), "") for side in sides]
        needed = [bool(side & there) for side in sides]
        kind = "decided" if any(words) else "open"
        count[kind] += 1
        if kind == "open" or "--all" in sys.argv:
            print(f"{kind}: pointers to {target[min(sides[0] | sides[1])]}")
            for side, word, own in zip(sides, words, needed):
                shown = sorted(side & there) or sorted(side)
                print(f"    {word or '?' if not any(words) else word or 'plain'}{'' if own else ' (only functions that the linker left out)'}: {', '.join(shown[:12])}"
                      + (f" and {len(shown) - 12} more" if len(shown) > 12 else ""))
    print(f"{count['decided']} groups are decided, {count['open']} are open; {len(g.clashes)} contradictions")
    return 1 if g.clashes else 0


if __name__ == "__main__":
    sys.exit(main())
