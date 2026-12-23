static void SLShard(int32 seed, FVector extent, FLinearColor tint, TArray<FVector>& pts, TArray<int32>& indices, TArray<FVector>& normals, TArray<FLinearColor>& colors)
{
    pts.Reset();
    indices.Reset();
    normals.Reset();
    colors.Reset();

    const double Ex = FMath::Abs(extent.X);
    const double Ey = FMath::Abs(extent.Y);
    const double Ez = FMath::Abs(extent.Z);
    if (Ex <= 1.0e-5 || Ey <= 1.0e-5 || Ez <= 1.0e-5)
    {
        return;
    }

    FRandomStream Rng(seed);
    auto Rand01 = [&Rng]() -> double
    {
        return static_cast<double>(Rng.FRand());
    };
    auto Range = [&Rand01](double Min, double Max) -> double
    {
        return Min + (Max - Min) * Rand01();
    };

    constexpr int32 SideCount = 7;
    const double TwoPi = 6.283185307179586476925286766559;
    const double Step = TwoPi / static_cast<double>(SideCount);

    FVector TopRing[SideCount];
    FVector ShoulderRing[SideCount];
    FVector WaistRing[SideCount];
    FVector BackRing[SideCount];

    // Irregular convex seven-sided facade outline.  Rings below are kept in
    // normalized XY while twisting, so anisotropic extents remain in bounds.
    const double Roll = Range(0.0, TwoPi);
    for (int32 i = 0; i < SideCount; ++i)
    {
        const double Angle = Roll + Step * (static_cast<double>(i) + Range(-0.13, 0.13));
        const double Radius = Range(0.82, 1.0) * 0.93;
        TopRing[i] = FVector(FMath::Cos(Angle) * Radius * Ex, FMath::Sin(Angle) * Radius * Ey, Ez);
    }

    const double TopCenterX = Range(-0.06, 0.06);
    const double TopCenterY = Range(-0.06, 0.06);
    const double BaseCenterX = Range(-0.025, 0.025);
    const double BaseCenterY = Range(-0.025, 0.025);
    const FVector TopHub(TopCenterX * Ex, TopCenterY * Ey, Ez);
    const FVector BaseHub(BaseCenterX * Ex, BaseCenterY * Ey, -Ez);

    // Chipped shoulder: an uneven inward pull with a ragged height profile.
    for (int32 i = 0; i < SideCount; ++i)
    {
        const double Shrink = Range(0.95, 0.985);
        const double JitterX = Range(-0.005, 0.005);
        const double JitterY = Range(-0.005, 0.005);
        const double Z = Range(0.26, 0.64) * Ez;
        ShoulderRing[i] = FVector(
            TopRing[i].X * Shrink + JitterX * Ex,
            TopRing[i].Y * Shrink + JitterY * Ey,
            Z);
    }

    // Mid fracture belt: slightly rotated and offset inward.
    const double MidTwist = Range(-0.055, 0.055);
    const double MidCos = FMath::Cos(MidTwist);
    const double MidSin = FMath::Sin(MidTwist);
    const double MidShiftX = Range(-0.022, 0.022);
    const double MidShiftY = Range(-0.022, 0.022);
    for (int32 i = 0; i < SideCount; ++i)
    {
        const double Shrink = Range(0.81, 0.855);
        const double JitterX = Range(-0.010, 0.010);
        const double JitterY = Range(-0.010, 0.010);
        const double Z = Range(-0.40, -0.10) * Ez;
        const double NX = ShoulderRing[i].X / Ex;
        const double NY = ShoulderRing[i].Y / Ey;
        WaistRing[i] = FVector(
            (Shrink * (NX * MidCos - NY * MidSin) + MidShiftX + JitterX) * Ex,
            (Shrink * (NX * MidSin + NY * MidCos) + MidShiftY + JitterY) * Ey,
            Z);
    }

    // Tapered, twisted root ring feeding the rough exposed back.
    const double BackTwist = Range(-0.10, 0.10);
    const double BackCos = FMath::Cos(BackTwist);
    const double BackSin = FMath::Sin(BackTwist);
    const double BackShiftX = Range(-0.03, 0.03);
    const double BackShiftY = Range(-0.03, 0.03);
    for (int32 i = 0; i < SideCount; ++i)
    {
        const double Shrink = Range(0.56, 0.67);
        const double JitterX = Range(-0.014, 0.014);
        const double JitterY = Range(-0.014, 0.014);
        const double Z = Range(-0.97, -0.81) * Ez;
        const double NX = WaistRing[i].X / Ex;
        const double NY = WaistRing[i].Y / Ey;
        BackRing[i] = FVector(
            (Shrink * (NX * BackCos - NY * BackSin) + BackShiftX + JitterX) * Ex,
            (Shrink * (NX * BackSin + NY * BackCos) + BackShiftY + JitterY) * Ey,
            Z);
    }

    pts.Reserve(192);
    indices.Reserve(192);
    normals.Reserve(192);
    colors.Reserve(192);

    // All vertices are face-local: flat fracture facets, clockwise in UE space.
    // The stored outward normal is deliberately the opposite of the cross product.
    auto AddTriangle = [&pts, &indices, &normals, &colors](const FVector& A, const FVector& B, const FVector& C, const FLinearColor& Color)
    {
        const FVector Cross = FVector::CrossProduct(B - A, C - A);
        const FVector Outward = -Cross;
        const double Length = Outward.Size();
        if (Length <= 1.0e-18)
        {
            return;
        }

        const FVector Normal = Outward / Length;
        const int32 Base = pts.Num();
        pts.Add(A);
        pts.Add(B);
        pts.Add(C);
        normals.Add(Normal);
        normals.Add(Normal);
        normals.Add(Normal);
        colors.Add(Color);
        colors.Add(Color);
        colors.Add(Color);
        indices.Add(Base);
        indices.Add(Base + 1);
        indices.Add(Base + 2);
    };

    // Subtle brightness and warm/cool drift within one material family.
    auto Tone = [&Range](float R, float G, float B, float Jitter, float Warmth) -> FLinearColor
    {
        const float Brightness = static_cast<float>(Range(-Jitter, Jitter));
        const float Temperature = static_cast<float>(Range(-Warmth, Warmth));
        return FLinearColor(
            FMath::Clamp(R + Brightness + Temperature, 0.01f, 0.95f),
            FMath::Clamp(G + Brightness, 0.01f, 0.95f),
            FMath::Clamp(B + Brightness - Temperature * 0.65f, 0.01f, 0.95f),
            1.0f);
    };

    // The +Z facade cap keeps the supplied tint unchanged and is the only
    // upward-facing surface.  Its fan is clockwise when viewed from +Z.
    for (int32 i = 0; i < SideCount; ++i)
    {
        AddTriangle(TopHub, TopRing[(i + 1) % SideCount], TopRing[i], tint);
    }

    // Triangulate each bent fracture quad with the diagonal exposing more
    // volume.  This removes inward folds while keeping the rough silhouette.
    auto AddBand = [&AddTriangle, &Tone, SideCount](const FVector* UpperRing, const FVector* LowerRing, float BaseR, float BaseG, float BaseB, float Jitter)
    {
        for (int32 i = 0; i < SideCount; ++i)
        {
            const int32 j = (i + 1) % SideCount;
            const FVector& U0 = UpperRing[i];
            const FVector& U1 = UpperRing[j];
            const FVector& L0 = LowerRing[i];
            const FVector& L1 = LowerRing[j];

            const double FirstVolume =
                FVector::DotProduct(U0, FVector::CrossProduct(U1, L1)) +
                FVector::DotProduct(U0, FVector::CrossProduct(L1, L0));
            const double SecondVolume =
                FVector::DotProduct(U0, FVector::CrossProduct(U1, L0)) +
                FVector::DotProduct(U1, FVector::CrossProduct(L1, L0));

            if (FirstVolume <= SecondVolume)
            {
                AddTriangle(U0, U1, L1, Tone(BaseR, BaseG, BaseB, Jitter, 0.010f));
                AddTriangle(U0, L1, L0, Tone(BaseR, BaseG, BaseB, Jitter, 0.010f));
            }
            else
            {
                AddTriangle(U0, U1, L0, Tone(BaseR, BaseG, BaseB, Jitter, 0.010f));
                AddTriangle(U1, L1, L0, Tone(BaseR, BaseG, BaseB, Jitter, 0.010f));
            }
        }
    };

    AddBand(TopRing, ShoulderRing, 0.430f, 0.445f, 0.425f, 0.045f);       // fresh pale cement
    AddBand(ShoulderRing, WaistRing, 0.310f, 0.325f, 0.315f, 0.035f);     // broken grey cement
    AddBand(WaistRing, BackRing, 0.225f, 0.235f, 0.225f, 0.028f);         // deeper weathered cement

    // The back is a shallow faceted cone.  One or two adjacent sectors expose
    // dark-brown aggregate; the first is a small raised, three-facet inclusion.
    const int32 AggregateStart = Rng.RandRange(0, SideCount - 1);
    const int32 AggregateCount = 1 + Rng.RandRange(0, 1);
    for (int32 i = 0; i < SideCount; ++i)
    {
        const int32 j = (i + 1) % SideCount;
        const FVector& T0 = BaseHub;
        const FVector& T1 = BackRing[i];
        const FVector& T2 = BackRing[j];
        int32 AggregateIndex = i - AggregateStart;
        if (AggregateIndex < 0)
        {
            AggregateIndex += SideCount;
        }

        if (AggregateIndex == 0)
        {
            const double U = Range(0.20, 0.32);
            const double V = Range(0.18, 0.30);
            const double W = 1.0 - U - V;
            const FVector PointOnFace = T0 * W + T1 * U + T2 * V;
            const FVector Outward = -FVector::CrossProduct(T1 - T0, T2 - T0);
            const FVector OutwardDir = Outward / Outward.Size();
            const double MaxRise = (PointOnFace.Z + Ez) / FMath::Max(1.0e-6, -OutwardDir.Z);
            const double Rise = FMath::Min(Range(0.022, 0.040) * Ez, MaxRise * 0.70);
            FVector BumpPoint = PointOnFace + OutwardDir * Rise;
            BumpPoint.X = FMath::Clamp(BumpPoint.X, -Ex, Ex);
            BumpPoint.Y = FMath::Clamp(BumpPoint.Y, -Ey, Ey);
            BumpPoint.Z = FMath::Clamp(BumpPoint.Z, -Ez, Ez);

            AddTriangle(T0, T1, BumpPoint, Tone(0.125f, 0.067f, 0.040f, 0.016f, 0.004f));
            AddTriangle(T1, T2, BumpPoint, Tone(0.140f, 0.078f, 0.045f, 0.014f, 0.004f));
            AddTriangle(T2, T0, BumpPoint, Tone(0.115f, 0.060f, 0.036f, 0.014f, 0.004f));
        }
        else if (AggregateIndex < AggregateCount)
        {
            AddTriangle(T0, T1, T2, Tone(0.170f, 0.095f, 0.055f, 0.018f, 0.004f));
        }
        else
        {
            AddTriangle(T0, T1, T2, Tone(0.225f, 0.235f, 0.225f, 0.030f, 0.010f));
        }
    }
}
