static void SLSubtract(const FCutFace& face,const TArray<FCutHalf>& planes,TArray<FCutFace>& kept,TArray<FCutFace>& removed)
{
    // All intermediates stay local. kept/removed are append-only.
    const double PlaneEps = 1e-9;       // centimetres, after normalising each plane
    const double MergeEpsSq = 1e-20;    // (1e-10 cm)^2, welded polygon corners
    const double MinCrossSq = 1e-18;    // squared length of edge cross product

    auto Clamp01 = [](double V) -> double
    {
        return V < 0.0 ? 0.0 : (V > 1.0 ? 1.0 : V);
    };

    auto MixVertex = [&](const FCutV& A, const FCutV& B, double T) -> FCutV
    {
        const double W = Clamp01(T);
        const float Wf = static_cast<float>(W);
        FCutV R;
        R.P = A.P + (B.P - A.P) * W;
        R.N = A.N + (B.N - A.N) * W;
        const double NLenSq = R.N.SizeSquared();
        if (NLenSq > 1e-24)
        {
            R.N *= 1.0 / FMath::Sqrt(NLenSq);
        }
        R.C.R = A.C.R + (B.C.R - A.C.R) * Wf;
        R.C.G = A.C.G + (B.C.G - A.C.G) * Wf;
        R.C.B = A.C.B + (B.C.B - A.C.B) * Wf;
        R.C.A = A.C.A + (B.C.A - A.C.A) * Wf;
        return R;
    };

    auto CrossLenSq = [](const FVector& A, const FVector& B, const FVector& C) -> double
    {
        const double Ux = B.X - A.X;
        const double Uy = B.Y - A.Y;
        const double Uz = B.Z - A.Z;
        const double Vx = C.X - A.X;
        const double Vy = C.Y - A.Y;
        const double Vz = C.Z - A.Z;
        const double X = Uy * Vz - Uz * Vy;
        const double Y = Uz * Vx - Ux * Vz;
        const double Z = Ux * Vy - Uy * Vx;
        return X * X + Y * Y + Z * Z;
    };

    auto IsDegenerate = [&](const FCutV& A, const FCutV& B, const FCutV& C) -> bool
    {
        return CrossLenSq(A.P, B.P, C.P) <= MinCrossSq;
    };

    if (IsDegenerate(face.A, face.B, face.C))
    {
        return;
    }

    auto SamePoint = [&](const FCutV& A, const FCutV& B) -> bool
    {
        const double Dx = A.P.X - B.P.X;
        const double Dy = A.P.Y - B.P.Y;
        const double Dz = A.P.Z - B.P.Z;
        return Dx * Dx + Dy * Dy + Dz * Dz <= MergeEpsSq;
    };

    auto AddUnique = [&](TArray<FCutV,TInlineAllocator<16>>& Polygon, const FCutV& V)
    {
        if (Polygon.Num() == 0 || !SamePoint(Polygon[Polygon.Num() - 1], V))
        {
            Polygon.Add(V);
        }
    };

    auto AppendTriangle = [&](TArray<FCutFace>& Dst, const FCutV& A, const FCutV& B, const FCutV& C)
    {
        if (IsDegenerate(A, B, C))
        {
            return;
        }
        FCutFace OutFace;
        OutFace.A = A;
        OutFace.B = B;
        OutFace.C = C;
        Dst.Add(OutFace);
    };

    auto AppendPolygon = [&](TArray<FCutFace>& Dst, const TArray<FCutV,TInlineAllocator<16>>& Polygon)
    {
        if (Polygon.Num() < 3)
        {
            return;
        }
        const FCutV& Root = Polygon[0];
        for (int32 I = 1; I + 1 < Polygon.Num(); ++I)
        {
            AppendTriangle(Dst, Root, Polygon[I], Polygon[I + 1]);
        }
    };

    // Splits one convex polygon into its inside and outside parts. Both outputs retain
    // the source cyclic order, so both polygons keep the source winding.
    auto SplitPolygon = [&](const TArray<FCutV,TInlineAllocator<16>>& Src, const TArray<double,TInlineAllocator<16>>& Dist, TArray<FCutV,TInlineAllocator<16>>& Inner, TArray<FCutV,TInlineAllocator<16>>& Outer)
    {
        const int32 Num = Src.Num();
        for (int32 I = 0; I < Num; ++I)
        {
            const int32 J = (I + Num - 1) % Num;
            const FCutV& S = Src[J];
            const FCutV& E = Src[I];
            const double DS = Dist[J];
            const double DE = Dist[I];
            const bool bInsideS = DS <= PlaneEps;
            const bool bInsideE = DE <= PlaneEps;

            if (bInsideS != bInsideE)
            {
                const double T = Clamp01(DS / (DS - DE));
                const FCutV Cut = MixVertex(S, E, T);
                AddUnique(Inner, Cut);
                AddUnique(Outer, Cut);
            }

            if (bInsideE)
            {
                AddUnique(Inner, E);
            }
            else
            {
                AddUnique(Outer, E);
            }
        }

        if (Inner.Num() > 1 && SamePoint(Inner[0], Inner[Inner.Num() - 1]))
        {
            Inner.RemoveAt(Inner.Num() - 1);
        }
        if (Outer.Num() > 1 && SamePoint(Outer[0], Outer[Outer.Num() - 1]))
        {
            Outer.RemoveAt(Outer.Num() - 1);
        }
    };

    // Reject in registers. Only cut the polygon against boundaries that actually
    // cross this triangle. Convex clipping cannot re-introduce a discarded edge.
    uint64 mask = 0;
    const bool classify = planes.Num() < 64;
    if (classify) {
        for (int k=0;k<planes.Num();k++) {
            const auto& b=planes[k];
            const double d=b.Limit+PlaneEps;
            int a=face.A.P.Dot(b.Axis)>d, f=face.B.P.Dot(b.Axis)>d, c=face.C.P.Dot(b.Axis)>d;
            if ((a&f&c)!=0) { kept.Add(face); return; }
            if ((a|f|c)!=0) mask|=(uint64(1)<<k);
        }
        if (!mask) { removed.Add(face); return; }
    }
    TArray<FCutV,TInlineAllocator<16>> Polygon;
    Polygon.Reserve(8);
    Polygon.Add(face.A);
    Polygon.Add(face.B);
    Polygon.Add(face.C);

    bool bUntouched = true;

    for (int32 PlaneIndex = 0; PlaneIndex < planes.Num(); ++PlaneIndex)
    {
        if (classify && !(mask & (uint64(1)<<PlaneIndex))) continue;
        const FCutHalf& Half = planes[PlaneIndex];
        const double AxisLenSq = Half.Axis.SizeSquared();
        if (AxisLenSq <= 1e-24)
        {
            continue;
        }

        const double InvAxisLen = 1.0 / FMath::Sqrt(AxisLenSq);
        const FVector Axis = Half.Axis * InvAxisLen;
        const double Limit = Half.Limit * InvAxisLen;

        TArray<double,TInlineAllocator<16>> Dist;
        Dist.Reserve(Polygon.Num());
        double MinD = 0.0;
        double MaxD = 0.0;

        for (int32 I = 0; I < Polygon.Num(); ++I)
        {
            const FVector& P = Polygon[I].P;
            const double D = P.X * Axis.X + P.Y * Axis.Y + P.Z * Axis.Z - Limit;
            Dist.Add(D);
            if (I == 0)
            {
                MinD = D;
                MaxD = D;
            }
            else
            {
                if (D < MinD) { MinD = D; }
                if (D > MaxD) { MaxD = D; }
            }
        }

        // Single-plane shortcuts: wholly inside keeps the current fragment intact;
        // wholly outside flushes it to kept and ends this triangle immediately.
        if (MaxD <= PlaneEps)
        {
            continue;
        }
        if (MinD > PlaneEps)
        {
            if (bUntouched)
            {
                kept.Add(face);
            }
            else
            {
                AppendPolygon(kept, Polygon);
            }
            return;
        }

        TArray<FCutV,TInlineAllocator<16>> Inner;
        TArray<FCutV,TInlineAllocator<16>> Outer;
        Inner.Reserve(Polygon.Num() + 1);
        Outer.Reserve(Polygon.Num() + 1);
        SplitPolygon(Polygon, Dist, Inner, Outer);

        // A piece cut away at this plane can never re-enter the convex intersection.
        if (Outer.Num() >= 3)
        {
            AppendPolygon(kept, Outer);
        }

        bUntouched = false;
        Polygon = Inner;
        if (Polygon.Num() < 3)
        {
            return;
        }
    }

    if (bUntouched)
    {
        removed.Add(face);
    }
    else
    {
        AppendPolygon(removed, Polygon);
    }
}
