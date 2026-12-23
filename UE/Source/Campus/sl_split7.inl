#pragma once
#include "CoreMinimal.h"

// Splits every triangle by dot(P - point, unitNormal) == 0.  The negative side
// is left, the positive side is right.  Caps are emitted only for closed cut
// loops; an open intersection chain is deliberately left open.
static bool SLSplit7(const FSurface& inSurf, FVector point, FVector unitNormal,
                     FSurface& left, FSurface& right, int32 seed)
{
    auto Clear = [](FSurface& S)
    {
        S.Pt.Reset(); S.Norm.Reset(); S.Ind.Reset(); S.Col.Reset();
    };
    if (&left == &right) { Clear(left); return false; }
    FSurface Saved;
    const bool bAlias = (&inSurf == &left || &inSurf == &right);
    if (bAlias) { Saved = inSurf; }
    const FSurface& Src = bAlias ? Saved : inSurf;
    Clear(left); Clear(right);

    auto Dot = [](const FVector& A, const FVector& B) -> double
    {
        return static_cast<double>(A.X) * B.X + static_cast<double>(A.Y) * B.Y + static_cast<double>(A.Z) * B.Z;
    };
    auto Cross = [](const FVector& A, const FVector& B) -> FVector
    {
        return FVector(static_cast<double>(A.Y) * B.Z - static_cast<double>(A.Z) * B.Y,
                       static_cast<double>(A.Z) * B.X - static_cast<double>(A.X) * B.Z,
                       static_cast<double>(A.X) * B.Y - static_cast<double>(A.Y) * B.X);
    };
    auto DistSq = [&](const FVector& A, const FVector& B) -> double
    {
        return Dot(A - B, A - B);
    };
    auto Unit = [&](const FVector& V) -> FVector
    {
        const double L = Dot(V, V);
        return L > 1e-30 ? V * (1.0 / FMath::Sqrt(L)) : FVector(0.0, 0.0, 0.0);
    };
    auto Finite = [](double V) -> bool { return FMath::IsFinite(V); };
    auto GoodP = [&](const FVector& P) -> bool { return Finite(P.X) && Finite(P.Y) && Finite(P.Z); };
    auto GoodV = [&](const FCutV& V) -> bool
    {
        return GoodP(V.P) && GoodP(V.N) && Finite(V.C.R) && Finite(V.C.G) && Finite(V.C.B) && Finite(V.C.A);
    };
    if (!GoodP(point) || !GoodP(unitNormal)) { return false; }
    const FVector N = Unit(unitNormal);
    if (Dot(N, N) < 0.5) { return false; }

    // One prepass fixes tolerances from the mesh extent and learns which
    // winding convention the caller uses (UE clockwise or mathematical CCW).
    double Lo[3] = {1e300, 1e300, 1e300}, Hi[3] = {-1e300, -1e300, -1e300};
    double WindVote = 0.0;
    int32 ValidSource = 0;
    for (int32 T = 0; T + 2 < Src.Ind.Num(); T += 3)
    {
        const int32 Ia = Src.Ind[T], Ib = Src.Ind[T + 1], Ic = Src.Ind[T + 2];
        if (Ia < 0 || Ib < 0 || Ic < 0 || Ia >= Src.Pt.Num() || Ib >= Src.Pt.Num() || Ic >= Src.Pt.Num()) { continue; }
        const FCutV A = Src.Vertex(Ia), B = Src.Vertex(Ib), C = Src.Vertex(Ic);
        if (!GoodV(A) || !GoodV(B) || !GoodV(C)) { continue; }
        const FVector P[3] = {A.P, B.P, C.P};
        for (int32 K = 0; K < 3; ++K)
        {
            Lo[0] = FMath::Min(Lo[0], static_cast<double>(P[K].X)); Hi[0] = FMath::Max(Hi[0], static_cast<double>(P[K].X));
            Lo[1] = FMath::Min(Lo[1], static_cast<double>(P[K].Y)); Hi[1] = FMath::Max(Hi[1], static_cast<double>(P[K].Y));
            Lo[2] = FMath::Min(Lo[2], static_cast<double>(P[K].Z)); Hi[2] = FMath::Max(Hi[2], static_cast<double>(P[K].Z));
        }
        const FVector G = Cross(B.P - A.P, C.P - A.P);
        if (Dot(G, G) > 0.0) { WindVote += Dot(G, A.N + B.N + C.N); ++ValidSource; }
    }
    if (ValidSource == 0) { return false; }
    const double Diag = FMath::Sqrt((Hi[0] - Lo[0]) * (Hi[0] - Lo[0]) +
                                    (Hi[1] - Lo[1]) * (Hi[1] - Lo[1]) + (Hi[2] - Lo[2]) * (Hi[2] - Lo[2]));
    if (!(Diag > 1e-12) || !Finite(Diag)) { return false; }
    const double WindingSign = WindVote >= 0.0 ? 1.0 : -1.0;
    const double PlaneEps = FMath::Max(Diag * 1e-7, 1e-9);
    const double Weld = FMath::Max(Diag * 1e-6, 1e-8);
    const double WeldSq = Weld * Weld;
    const double MinCrossSq = FMath::Max(Diag * Diag * Diag * Diag * 1e-24, 1e-30);
    const double AreaEps = FMath::Max(Diag * Diag * 1e-16, WeldSq * 1e-3);

    const FVector Helper = FMath::Abs(N.X) < 0.8 ? FVector(1.0, 0.0, 0.0) : FVector(0.0, 1.0, 0.0);
    const FVector U = Unit(Cross(Helper, N));
    const FVector V = Cross(N, U);

    auto Hash01 = [](uint32 H) -> double
    {
        H ^= H >> 16; H *= 0x7feb352du; H ^= H >> 15; H *= 0x846ca68bu; H ^= H >> 16;
        return static_cast<double>(H & 0x00ffffffu) * (1.0 / 16777216.0);
    };
    auto Concrete = [&](const FVector& P) -> FLinearColor
    {
        const double Cell = FMath::Max(Diag * 0.035, 1e-5);
        const uint32 Ix = static_cast<uint32>(static_cast<int32>(FMath::FloorToDouble((P.X - point.X) / Cell)));
        const uint32 Iy = static_cast<uint32>(static_cast<int32>(FMath::FloorToDouble((P.Y - point.Y) / Cell)));
        const uint32 Iz = static_cast<uint32>(static_cast<int32>(FMath::FloorToDouble((P.Z - point.Z) / Cell)));
        uint32 H = static_cast<uint32>(seed) * 0x9e3779b1u ^ Ix * 0x85ebca77u ^ Iy * 0xc2b2ae3du ^ Iz * 0x27d4eb2fu;
        H ^= H >> 16; H *= 0x7feb352du; H ^= H >> 15; H *= 0x846ca68bu; H ^= H >> 16;
        const double Tone = 0.31 + 0.18 * Hash01(H);
        const double Warm = (Hash01(H ^ 0xa511e9b3u) - 0.5) * 0.055;
        const double Grit = (Hash01(H ^ 0x63d83595u) - 0.5) * 0.045;
        auto Tone01 = [](double X) -> float { return static_cast<float>(FMath::Clamp(X, 0.12, 0.72)); };
        return FLinearColor(Tone01(Tone + Warm + Grit), Tone01(Tone * 0.965 + 0.12 * Warm + Grit),
                            Tone01(Tone * 0.905 - 0.45 * Warm + Grit), 1.0f);
    };
    auto Mix = [&](const FCutV& A, const FCutV& B, double T, const FVector& FallbackN) -> FCutV
    {
        T = FMath::Clamp(T, 0.0, 1.0);
        const float Tf = static_cast<float>(T);
        FCutV R;
        R.P = A.P + (B.P - A.P) * T;
        R.N = A.N + (B.N - A.N) * T;
        const double NLen = Dot(R.N, R.N);
        R.N = NLen > 1e-24 ? R.N * (1.0 / FMath::Sqrt(NLen)) : FallbackN;
        R.C = FLinearColor(A.C.R + (B.C.R - A.C.R) * Tf, A.C.G + (B.C.G - A.C.G) * Tf,
                           A.C.B + (B.C.B - A.C.B) * Tf, A.C.A + (B.C.A - A.C.A) * Tf);
        return R;
    };

    struct FSV { FCutV W; double D; };
    struct FCE { FVector A, B; };
    TArray<FCE> CutEdge[2];
    int32 OutCount[2] = {0, 0};
    auto EmitTri = [&](int32 Side, const FCutV& A, const FCutV& B, const FCutV& C) -> bool
    {
        const FVector G = Cross(B.P - A.P, C.P - A.P);
        if (!(Dot(G, G) > MinCrossSq)) { return false; }
        (Side == 0 ? left : right).Tri(A, B, C);
        ++OutCount[Side];
        return true;
    };
    auto SameW = [&](const FSV& A, const FSV& B) -> bool
    {
        return A.D == 0.0 && B.D == 0.0 && DistSq(A.W.P, B.W.P) <= WeldSq;
    };
    auto Push = [&](TArray<FSV, TInlineAllocator<8>>& Poly, const FSV& V)
    {
        if (Poly.Num() == 0 || !SameW(Poly.Last(), V)) { Poly.Add(V); }
    };
    auto Clip = [&](int32 Side, const FCutV* TV, const double* TD, const FVector& FallbackN,
                    TArray<FSV, TInlineAllocator<8>>& Poly)
    {
        Poly.Reset();
        for (int32 I = 0; I < 3; ++I)
        {
            const int32 J = (I + 2) % 3;
            const bool bInS = Side == 0 ? TD[J] <= 0.0 : TD[J] >= 0.0;
            const bool bInE = Side == 0 ? TD[I] <= 0.0 : TD[I] >= 0.0;
            if (bInS != bInE)
            {
                double T = TD[J] / (TD[J] - TD[I]);
                T = FMath::Clamp(T, 0.0, 1.0);
                Push(Poly, FSV{Mix(TV[J], TV[I], T, FallbackN), 0.0});
            }
            if (bInE) { Push(Poly, FSV{TV[I], TD[I]}); }
        }
    };
    auto EmitPoly = [&](int32 Side, TArray<FSV, TInlineAllocator<8>>& Poly)
    {
        const int32 Count = Poly.Num();
        if (Count < 3) { return; }
        bool bAny = false;
        if (Count == 3)
        {
            bAny = EmitTri(Side, Poly[0].W, Poly[1].W, Poly[2].W);
        }
        else if (Count == 4)
        {
            if (DistSq(Poly[0].W.P, Poly[2].W.P) <= DistSq(Poly[1].W.P, Poly[3].W.P))
            {
                const bool bA = EmitTri(Side, Poly[0].W, Poly[1].W, Poly[2].W);
                const bool bB = EmitTri(Side, Poly[0].W, Poly[2].W, Poly[3].W);
                bAny = bA || bB;
            }
            else
            {
                const bool bA = EmitTri(Side, Poly[0].W, Poly[1].W, Poly[3].W);
                const bool bB = EmitTri(Side, Poly[1].W, Poly[2].W, Poly[3].W);
                bAny = bA || bB;
            }
        }
        else
        {
            for (int32 I = 1; I + 1 < Count; ++I)
            {
                const bool bAdd = EmitTri(Side, Poly[0].W, Poly[I].W, Poly[I + 1].W);
                bAny = bAny || bAdd;
            }
        }
        if (!bAny) { return; }
        for (int32 I = 0; I < Count; ++I)
        {
            const int32 J = (I + 1) % Count;
            if (Poly[I].D == 0.0 && Poly[J].D == 0.0)
            {
                CutEdge[Side].Add(FCE{Poly[I].W.P, Poly[J].W.P});
            }
        }
    };

    for (int32 T = 0; T + 2 < Src.Ind.Num(); T += 3)
    {
        const int32 Ia = Src.Ind[T], Ib = Src.Ind[T + 1], Ic = Src.Ind[T + 2];
        if (Ia < 0 || Ib < 0 || Ic < 0 || Ia >= Src.Pt.Num() || Ib >= Src.Pt.Num() || Ic >= Src.Pt.Num()) { continue; }
        const FCutV A = Src.Vertex(Ia), B = Src.Vertex(Ib), C = Src.Vertex(Ic);
        if (!GoodV(A) || !GoodV(B) || !GoodV(C)) { continue; }
        const FVector G = Cross(B.P - A.P, C.P - A.P);
        if (!(Dot(G, G) > MinCrossSq)) { continue; }
        auto PlaneD = [&](const FVector& P) -> double
        {
            const double D = Dot(P - point, N);
            return FMath::Abs(D) <= PlaneEps ? 0.0 : D;
        };
        const double D[3] = {PlaneD(A.P), PlaneD(B.P), PlaneD(C.P)};
        const FCutV* Verts[3] = {&A, &B, &C};
        if (D[0] == 0.0 && D[1] == 0.0 && D[2] == 0.0)
        {
            EmitTri(Dot(A.N + B.N + C.N, N) < 0.0 ? 1 : 0, A, B, C);
            continue;
        }
        const bool bAllLeft = D[0] <= 0.0 && D[1] <= 0.0 && D[2] <= 0.0;
        const bool bAllRight = D[0] >= 0.0 && D[1] >= 0.0 && D[2] >= 0.0;
        if (bAllLeft || bAllRight)
        {
            const int32 Side = bAllLeft ? 0 : 1;
            if (!EmitTri(Side, A, B, C)) { continue; }
            for (int32 I = 0; I < 3; ++I)
            {
                const int32 J = (I + 1) % 3;
                if (D[I] == 0.0 && D[J] == 0.0)
                {
                    CutEdge[Side].Add(FCE{Verts[I]->P, Verts[J]->P});
                }
            }
            continue;
        }
        const FCutV TV[3] = {A, B, C};
        const FVector FallbackN = Unit(G) * WindingSign;
        for (int32 Side = 0; Side < 2; ++Side)
        {
            TArray<FSV, TInlineAllocator<8>> Poly;
            Clip(Side, TV, D, FallbackN, Poly);
            EmitPoly(Side, Poly);
        }
    }

    struct FV2 { FVector P; double X, Y; };
    struct FLoop { TArray<FV2> V; double Area2 = 0.0; int32 Owner = -1; };
    struct FCapTri { FV2 A, B, C; };
    auto Orient = [](const FV2& A, const FV2& B, const FV2& C) -> double
    {
        return (B.X - A.X) * (C.Y - A.Y) - (B.Y - A.Y) * (C.X - A.X);
    };
    auto Same2 = [&](const FV2& A, const FV2& B) -> bool
    {
        const double Dx = A.X - B.X, Dy = A.Y - B.Y;
        return Dx * Dx + Dy * Dy <= WeldSq;
    };
    auto InPoly = [](const TArray<FV2>& L, const FV2& P) -> bool
    {
        bool bIn = false;
        for (int32 I = 0, J = L.Num() - 1; I < L.Num(); J = I++)
        {
            const FV2& A = L[I];
            const FV2& B = L[J];
            if (((A.Y > P.Y) != (B.Y > P.Y)) &&
                P.X < (B.X - A.X) * (P.Y - A.Y) / (B.Y - A.Y) + A.X)
            {
                bIn = !bIn;
            }
        }
        return bIn;
    };
    auto OnSeg = [&](const FV2& P, const FV2& A, const FV2& B) -> bool
    {
        const double T = Weld * 0.25;
        return P.X >= FMath::Min(A.X, B.X) - T && P.X <= FMath::Max(A.X, B.X) + T &&
               P.Y >= FMath::Min(A.Y, B.Y) - T && P.Y <= FMath::Max(A.Y, B.Y) + T &&
               FMath::Abs(Orient(A, B, P)) <= AreaEps * 8.0;
    };
    auto Hits = [&](const FV2& A, const FV2& B, const FV2& C, const FV2& D) -> bool
    {
        const double T = Weld * 0.25;
        if (FMath::Max(A.X, B.X) + T < FMath::Min(C.X, D.X) || FMath::Max(C.X, D.X) + T < FMath::Min(A.X, B.X) ||
            FMath::Max(A.Y, B.Y) + T < FMath::Min(C.Y, D.Y) || FMath::Max(C.Y, D.Y) + T < FMath::Min(A.Y, B.Y)) { return false; }
        const double O1 = Orient(A, B, C), O2 = Orient(A, B, D);
        const double O3 = Orient(C, D, A), O4 = Orient(C, D, B);
        const double E = AreaEps * 8.0;
        if (((O1 > E && O2 < -E) || (O1 < -E && O2 > E)) &&
            ((O3 > E && O4 < -E) || (O3 < -E && O4 > E))) { return true; }
        return (FMath::Abs(O1) <= E && OnSeg(C, A, B)) || (FMath::Abs(O2) <= E && OnSeg(D, A, B)) ||
               (FMath::Abs(O3) <= E && OnSeg(A, C, D)) || (FMath::Abs(O4) <= E && OnSeg(B, C, D));
    };
    auto InTri = [&](const FV2& P, const FV2& A, const FV2& B, const FV2& C) -> bool
    {
        const double E = AreaEps * 8.0;
        return Orient(A, B, P) >= -E && Orient(B, C, P) >= -E && Orient(C, A, P) >= -E;
    };

    auto BuildCap = [&](int32 Side)
    {
        TArray<FCE>& Edges = CutEdge[Side];
        if (Edges.Num() < 3) { return; }
        const double YSign = (Side == 0 ? 1.0 : -1.0) * WindingSign;
        const FVector Anchor = Edges[0].A;
        const double Cell = Weld * 2.0;
        TArray<FVector> Pos;
        TArray<int32> Next;
        TMap<FIntVector, int32> Head;
        auto NodeAt = [&](const FVector& P) -> int32
        {
            const int32 Gx = static_cast<int32>(FMath::FloorToDouble((P.X - Anchor.X) / Cell));
            const int32 Gy = static_cast<int32>(FMath::FloorToDouble((P.Y - Anchor.Y) / Cell));
            const int32 Gz = static_cast<int32>(FMath::FloorToDouble((P.Z - Anchor.Z) / Cell));
            for (int32 Dz = -1; Dz <= 1; ++Dz)
            for (int32 Dy = -1; Dy <= 1; ++Dy)
            for (int32 Dx = -1; Dx <= 1; ++Dx)
            {
                for (int32 I = Head.FindRef(FIntVector(Gx + Dx, Gy + Dy, Gz + Dz)) - 1; I >= 0; I = Next[I])
                {
                    if (DistSq(P, Pos[I]) <= WeldSq) { return I; }
                }
            }
            const int32 Id = Pos.Num();
            Pos.Add(P);
            Next.Add(Head.FindRef(FIntVector(Gx, Gy, Gz)) - 1);
            Head.Add(FIntVector(Gx, Gy, Gz), Id + 1);
            return Id;
        };
        TArray<int32> EA, EB;
        EA.Reserve(Edges.Num());
        EB.Reserve(Edges.Num());
        for (const FCE& E : Edges)
        {
            const int32 A = NodeAt(E.B), B = NodeAt(E.A);
            if (A != B) { EA.Add(A); EB.Add(B); }
        }
        if (EA.Num() < 3) { return; }
        TArray<int32> DegIn, DegOut, OutEdge, Used;
        DegIn.Init(0, Pos.Num());
        DegOut.Init(0, Pos.Num());
        OutEdge.Init(-1, Pos.Num());
        for (int32 E = 0; E < EA.Num(); ++E)
        {
            ++DegOut[EA[E]];
            ++DegIn[EB[E]];
            OutEdge[EA[E]] = OutEdge[EA[E]] == -1 ? E : -2;
        }
        Used.Init(0, EA.Num());
        auto Project = [&](const FVector& P) -> FV2
        {
            const FVector R = P - point;
            return FV2{P, Dot(R, U), YSign * Dot(R, V)};
        };
        TArray<FLoop> Loops;
        for (int32 E = 0; E < EA.Num(); ++E)
        {
            if (Used[E]) { continue; }
            FLoop L;
            const int32 Start = EA[E];
            int32 Cur = Start;
            bool bOk = true;
            for (int32 Step = 0; Step <= EA.Num(); ++Step)
            {
                if (Cur < 0 || Cur >= Pos.Num() || DegIn[Cur] != 1 || DegOut[Cur] != 1) { bOk = false; break; }
                const int32 Ne = OutEdge[Cur];
                if (Ne < 0 || Used[Ne]) { bOk = false; break; }
                Used[Ne] = 1;
                L.V.Add(Project(Pos[Cur]));
                Cur = EB[Ne];
                if (Cur == Start) { break; }
                if (Step == EA.Num()) { bOk = false; }
            }
            if (!bOk || Cur != Start || L.V.Num() < 3) { continue; }
            for (int32 I = 0; I < L.V.Num(); ++I)
            {
                const FV2& A = L.V[I];
                const FV2& B = L.V[(I + 1) % L.V.Num()];
                L.Area2 += A.X * B.Y - B.X * A.Y;
            }
            if (FMath::Abs(L.Area2) > AreaEps) { Loops.Add(MoveTemp(L)); }
        }
        for (int32 H = 0; H < Loops.Num(); ++H)
        {
            if (Loops[H].Area2 >= -AreaEps) { continue; }
            int32 Best = -1;
            for (int32 O = 0; O < Loops.Num(); ++O)
            {
                if (Loops[O].Area2 > AreaEps && InPoly(Loops[O].V, Loops[H].V[0]) &&
                    (Best < 0 || Loops[O].Area2 < Loops[Best].Area2)) { Best = O; }
            }
            if (Best >= 0) { Loops[H].Owner = Best; }
        }
        const FVector CapN = Side == 0 ? N : N * -1.0;
        auto EmitCap = [&](const FCapTri& T)
        {
            FCutV A, B, C;
            A.P = T.A.P; B.P = T.B.P; C.P = T.C.P;
            A.N = B.N = C.N = CapN;
            A.C = Concrete(A.P); B.C = Concrete(B.P); C.C = Concrete(C.P);
            EmitTri(Side, A, B, C);
        };
        for (int32 O = 0; O < Loops.Num(); ++O)
        {
            if (Loops[O].Area2 <= AreaEps) { continue; }
            TArray<int32> HoleIds;
            for (int32 H = 0; H < Loops.Num(); ++H)
            {
                if (Loops[H].Owner == O) { HoleIds.Add(H); }
            }
            TArray<FV2> Poly = Loops[O].V;
            TArray<int32> Done;
            Done.Init(0, HoleIds.Num());
            bool bOk = true;
            for (int32 Merge = 0; Merge < HoleIds.Num() && bOk; ++Merge)
            {
                int32 Slot = -1, Hi = 0;
                double Rightmost = -1e300;
                for (int32 S = 0; S < HoleIds.Num(); ++S)
                {
                    if (Done[S]) { continue; }
                    const TArray<FV2>& HV = Loops[HoleIds[S]].V;
                    int32 LocalHi = 0;
                    for (int32 K = 1; K < HV.Num(); ++K)
                    {
                        if (HV[K].X > HV[LocalHi].X || (HV[K].X == HV[LocalHi].X && HV[K].Y > HV[LocalHi].Y)) { LocalHi = K; }
                    }
                    if (Slot < 0 || HV[LocalHi].X > Rightmost) { Slot = S; Hi = LocalHi; Rightmost = HV[LocalHi].X; }
                }
                if (Slot < 0) { bOk = false; break; }
                const TArray<FV2>& Hole = Loops[HoleIds[Slot]].V;
                const FV2 Hp = Hole[Hi];
                auto Blocked = [&](const FV2& PA, const FV2& PB) -> bool
                {
                    auto Touch = [&](const FV2& X) { return Same2(X, PA) || Same2(X, PB); };
                    for (int32 I = 0, J = Poly.Num() - 1; I < Poly.Num(); J = I++)
                    {
                        const FV2& A = Poly[J];
                        const FV2& B = Poly[I];
                        if (!Touch(A) && !Touch(B) && Hits(PA, PB, A, B)) { return true; }
                    }
                    for (int32 S = 0; S < HoleIds.Num(); ++S)
                    {
                        if (Done[S]) { continue; }
                        const TArray<FV2>& HV = Loops[HoleIds[S]].V;
                        for (int32 I = 0, J = HV.Num() - 1; I < HV.Num(); J = I++)
                        {
                            const FV2& A = HV[J];
                            const FV2& B = HV[I];
                            if (!Touch(A) && !Touch(B) && Hits(PA, PB, A, B)) { return true; }
                        }
                    }
                    return false;
                };
                int32 BestPi = -1;
                double BestDist = 1e300;
                for (int32 Pi = 0; Pi < Poly.Num(); ++Pi)
                {
                    const FV2& Pc = Poly[Pi];
                    const double DS = (Hp.X - Pc.X) * (Hp.X - Pc.X) + (Hp.Y - Pc.Y) * (Hp.Y - Pc.Y);
                    if (DS >= BestDist || Same2(Hp, Pc)) { continue; }
                    const FV2 Mid{Hp.P, (Hp.X + Pc.X) * 0.5, (Hp.Y + Pc.Y) * 0.5};
                    if (!InPoly(Poly, Mid)) { continue; }
                    bool bInHole = false;
                    for (int32 S = 0; S < HoleIds.Num(); ++S)
                    {
                        if (!Done[S] && InPoly(Loops[HoleIds[S]].V, Mid)) { bInHole = true; break; }
                    }
                    if (bInHole || Blocked(Hp, Pc)) { continue; }
                    BestPi = Pi;
                    BestDist = DS;
                }
                if (BestPi < 0) { bOk = false; break; }
                TArray<FV2> NP;
                NP.Reserve(Poly.Num() + Hole.Num() + 2);
                for (int32 K = 0; K <= BestPi; ++K) { NP.Add(Poly[K]); }
                for (int32 K = 0; K <= Hole.Num(); ++K) { NP.Add(Hole[(Hi + K) % Hole.Num()]); }
                for (int32 K = BestPi; K < Poly.Num(); ++K) { NP.Add(Poly[K]); }
                Poly = MoveTemp(NP);
                Done[Slot] = 1;
            }
            TArray<FCapTri> CapTris;
            while (bOk && Poly.Num() > 3)
            {
                const int32 Count = Poly.Num();
                int32 Best = -1;
                double BestScore = -1.0;
                for (int32 I = 0; I < Count; ++I)
                {
                    const FV2& A = Poly[(I + Count - 1) % Count];
                    const FV2& B = Poly[I];
                    const FV2& C = Poly[(I + 1) % Count];
                    const double Cr = Orient(A, B, C);
                    if (Cr <= AreaEps) { continue; }
                    bool bEar = true;
                    for (int32 K = 0; K < Count; ++K)
                    {
                        if (K == I || K == (I + Count - 1) % Count || K == (I + 1) % Count) { continue; }
                        const FV2& Q = Poly[K];
                        if (Same2(Q, A) || Same2(Q, B) || Same2(Q, C)) { continue; }
                        if (InTri(Q, A, B, C)) { bEar = false; break; }
                    }
                    if (!bEar) { continue; }
                    const double Ab = (A.X - B.X) * (A.X - B.X) + (A.Y - B.Y) * (A.Y - B.Y);
                    const double Bc = (B.X - C.X) * (B.X - C.X) + (B.Y - C.Y) * (B.Y - C.Y);
                    const double Ca = (C.X - A.X) * (C.X - A.X) + (C.Y - A.Y) * (C.Y - A.Y);
                    const double Score = Cr / (Ab + Bc + Ca + 1e-300);
                    if (Score > BestScore) { BestScore = Score; Best = I; }
                }
                if (Best < 0) { bOk = false; break; }
                CapTris.Add(FCapTri{Poly[(Best + Count - 1) % Count], Poly[Best], Poly[(Best + 1) % Count]});
                Poly.RemoveAt(Best);
            }
            if (bOk && Poly.Num() == 3)
            {
                const double A = Orient(Poly[0], Poly[1], Poly[2]);
                if (A > AreaEps) { CapTris.Add(FCapTri{Poly[0], Poly[1], Poly[2]}); }
                else if (A < -AreaEps) { bOk = false; }
            }
            if (!bOk) { continue; }
            for (const FCapTri& T : CapTris) { EmitCap(T); }
        }
    };
    BuildCap(0);
    BuildCap(1);
    if (OutCount[0] == 0 || OutCount[1] == 0)
    {
        Clear(left); Clear(right);
        return false;
    }
    return true;
}
