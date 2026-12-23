static bool SLRay(const FVector& start,const FVector& direction,const FBox& bounds,const TArray<FVector>& points,const TArray<int32>& indices,double& nearest,FVector& surfaceNormal)
{
    // nearest is the current closest hit distance along the unit ray. A hit must be strictly closer.
    if (!(nearest > 0.0))
    {
        return false;
    }
    if (bounds.Min.X > bounds.Max.X || bounds.Min.Y > bounds.Max.Y || bounds.Min.Z > bounds.Max.Z)
    {
        return false;
    }
    if (points.Num() == 0 || indices.Num() < 3)
    {
        return false;
    }

    // Slab test against the AABB, already clipped to the useful ray interval [0, nearest).
    double RangeMin = 0.0;
    double RangeMax = nearest;

    auto ClipSlab = [](double Origin, double Dir, double Lo, double Hi, double& TMin, double& TMax) -> bool
    {
        if (Dir == 0.0)
        {
            return Origin >= Lo && Origin <= Hi;
        }
        const double InvDir = 1.0 / Dir;
        double Enter = (Lo - Origin) * InvDir;
        double Leave = (Hi - Origin) * InvDir;
        if (Enter > Leave)
        {
            const double Temp = Enter;
            Enter = Leave;
            Leave = Temp;
        }
        if (Enter > TMin)
        {
            TMin = Enter;
        }
        if (Leave < TMax)
        {
            TMax = Leave;
        }
        return TMin <= TMax;
    };

    if (!ClipSlab(start.X, direction.X, bounds.Min.X, bounds.Max.X, RangeMin, RangeMax) ||
        !ClipSlab(start.Y, direction.Y, bounds.Min.Y, bounds.Max.Y, RangeMin, RangeMax) ||
        !ClipSlab(start.Z, direction.Z, bounds.Min.Z, bounds.Max.Z, RangeMin, RangeMax) ||
        RangeMax <= 0.0 || !(RangeMin < nearest))
    {
        return false;
    }

    const double BaryEps = 1e-12;
    const double ParallelEps = 1e-12;
    bool bUpdated = false;

    for (int32 Tri = 0; Tri + 2 < indices.Num(); Tri += 3)
    {
        const int32 I0 = indices[Tri];
        const int32 I1 = indices[Tri + 1];
        const int32 I2 = indices[Tri + 2];
        if (I0 < 0 || I1 < 0 || I2 < 0 || I0 >= points.Num() || I1 >= points.Num() || I2 >= points.Num())
        {
            continue;
        }

        const FVector& P0 = points[I0];
        const FVector E1 = points[I1] - P0;
        const FVector E2 = points[I2] - P0;
        const double E1LenSq = E1.SizeSquared();
        const double E2LenSq = E2.SizeSquared();
        const FVector Normal = FVector::CrossProduct(E1, E2);
        const double AreaSq = Normal.SizeSquared();

        // Reject zero-length, collinear, and numerically paper-thin faces.
        if (!(AreaSq > 0.0) || AreaSq <= 1e-24 * E1LenSq * E2LenSq)
        {
            continue;
        }

        // Double-sided Moller-Trumbore: only reject rays lying in the face plane.
        const FVector Pvec = FVector::CrossProduct(direction, E2);
        const double Det = E1.Dot(Pvec);
        const double AbsDet = Det < 0.0 ? -Det : Det;
        if (AbsDet <= ParallelEps * FMath::Sqrt(AreaSq))
        {
            continue;
        }

        const double InvDet = 1.0 / Det;
        const FVector Tvec = start - P0;
        const double U = Tvec.Dot(Pvec) * InvDet;
        if (U < -BaryEps || U > 1.0 + BaryEps)
        {
            continue;
        }

        const FVector Qvec = FVector::CrossProduct(Tvec, E1);
        const double V = direction.Dot(Qvec) * InvDet;
        if (V < -BaryEps || U + V > 1.0 + BaryEps)
        {
            continue;
        }

        const double T = E2.Dot(Qvec) * InvDet;
        if (T > 0.0 && T < nearest)
        {
            nearest = T;
            bUpdated = true;

            // Det = -direction dot (E1 x E2). Pick the geometric normal facing the ray origin.
            const FVector FacingNormal = Det > 0.0 ? Normal : -Normal;
            surfaceNormal = FacingNormal * (1.0 / FMath::Sqrt(AreaSq));
        }
    }

    return bUpdated;
}
