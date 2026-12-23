static void LocalDust(int kind,double age,double seed,double spin,FVector d,FVector &offset,double &size,double &opacity,FLinearColor &color,double &roll)
{
    // Camera looks along +X, so the visible wall face is at X=0 and -X comes out toward the lens.
    // +Y is screen right, +Z is screen up. Every returned offset and size is in centimetres.
    offset = FVector(0.0, 0.0, 0.0);
    size = 0.0;
    opacity = 0.0;
    color = FLinearColor(0.0f, 0.0f, 0.0f, 1.0f);
    roll = 0.0;

    const double Pi = 3.14159265358979323846;
    const double TwoPi = 6.28318530717958647692;

    auto Clamp01 = [](double V) -> double { return V < 0.0 ? 0.0 : (V > 1.0 ? 1.0 : V); };
    auto ClampD = [](double V, double Lo, double Hi) -> double { return V < Lo ? Lo : (V > Hi ? Hi : V); };
    auto Lerp = [](double A, double B, double T) -> double { return A + (B - A) * T; };
    auto Frac = [](double V) -> double { return V - FMath::FloorToDouble(V); };
    auto Wrap360 = [](double V) -> double { return V - 360.0 * FMath::FloorToDouble(V / 360.0); };
    auto Smooth = [&](double A, double B, double X) -> double
    {
        const double U = Clamp01((X - A) / (B - A));
        return U * U * (3.0 - 2.0 * U);
    };

    roll = Wrap360(spin);
    if (kind != 1 && kind != 2)
    {
        return;
    }
    // Negative age is the quiet pre-roll. All cards have ended before four seconds.
    if (!(age > 0.0) || age >= 4.0)
    {
        return;
    }

    const double S = Clamp01(seed);
    const double Sn = Wrap360(spin) / 360.0;
    double Dx = ClampD(d.X, -1.0, 1.0);
    double Dy = ClampD(d.Y, -1.0, 1.0);
    const double Dz = ClampD(d.Z, 0.0, 1.0);
    const double D2 = Dx * Dx + Dy * Dy;
    if (D2 > 1.0)
    {
        const double InvD = 1.0 / FMath::Sqrt(D2);
        Dx *= InvD;
        Dy *= InvD;
    }

    // Pure in-function hash: no RNG state, no allocations, and every card is reproducible per frame.
    auto Rnd = [&](double K) -> double
    {
        const double H = FMath::Sin(S * 127.13 + Sn * 311.73 + Dx * 41.17 + Dy * 67.31 + Dz * 89.57 + K * 53.17) * 43758.5453123;
        return Frac(H);
    };

    if (kind == 1)
    {
        // 24 heated soot cards. A fast expanding torus keeps a readable hole in its centre.
        const double Delay = 0.034 * Rnd(1.0);
        const double Ta = age - Delay;
        if (Ta <= 0.0)
        {
            return;
        }

        const double Theta = TwoPi * Frac(S + 0.070 * Dy + 0.035 * Dx);
        const double DirY = FMath::Cos(Theta);
        const double DirZ = FMath::Sin(Theta);

        // Lateral burst: violent expansion at first, then a slow outward creep.
        const double BurstR = Lerp(38.0, 56.0, Rnd(2.0)) * Lerp(0.98, 1.07, Rnd(3.0)) * (0.99 + 0.05 * Dz);
        const double DriftR = Lerp(7.5, 12.5, Rnd(4.0));
        const double R0 = Lerp(1.5, 4.0, Rnd(5.0));
        const double TauR = Lerp(0.125, 0.16, Rnd(6.0));
        const double PlumeRadius = R0 + BurstR * (1.0 - FMath::Exp(-Ta / TauR)) + DriftR * Ta;

        // Camera-side punch. It is always toward -X, never through the wall.
        const double Out0 = Lerp(0.8, 1.8, Rnd(7.0));
        const double OutBurst = Lerp(8.0, 18.0, Rnd(8.0)) * (0.94 + 0.10 * Dz);
        const double OutDrift = Lerp(3.5, 8.0, Rnd(9.0));
        const double TauX = Lerp(0.075, 0.11, Rnd(10.0));
        const double Out = Out0 + OutBurst * (1.0 - FMath::Exp(-Ta / TauX)) + OutDrift * Ta;

        // Heat lift builds after the initial burst, so later smoke peels upward and away.
        const double RiseV = Lerp(6.5, 13.5, Rnd(11.0)) + 2.5 * Dz;
        const double RiseTau = Lerp(0.50, 0.70, Rnd(12.0));
        const double Rise = RiseV * (Ta - RiseTau * (1.0 - FMath::Exp(-Ta / RiseTau)));
        const double WindY = Lerp(-3.5, 4.5, Rnd(13.0)) + 2.5 * Dx;

        // Two incommensurate harmonics give each card a lazy curl without frame-to-frame noise.
        const double WobbleEnv = (1.0 - FMath::Exp(-Ta / 0.55)) * (0.55 + 0.22 * Ta);
        const double WAmpY = Lerp(1.4, 5.6, Rnd(14.0));
        const double WAmpZ = Lerp(0.8, 3.0, Rnd(15.0));
        const double WFreq = Lerp(2.2, 4.1, Rnd(16.0));
        const double Phase = TwoPi * Rnd(17.0);
        const double WobY = WAmpY * WobbleEnv * (FMath::Sin(WFreq * Ta + Phase) + 0.32 * FMath::Sin(2.17 * WFreq * Ta + 1.63 * Phase));
        const double WobZ = WAmpZ * WobbleEnv * (FMath::Cos(0.87 * WFreq * Ta + 1.31 * Phase) + 0.28 * FMath::Sin(1.91 * WFreq * Ta + 0.77 * Phase));

        offset.X = -(Out + 0.10 * WobY);
        offset.Y = PlumeRadius * DirY + WindY * Ta + WobY;
        offset.Z = PlumeRadius * DirZ + Rise + WobZ;

        // Full card width in cm: compact dense puffs that grow into modest, soft veils.
        const double BirthW = Lerp(7.0, 13.0, Rnd(18.0));
        const double GrowW = Lerp(15.0, 23.0, Rnd(19.0));
        const double TauW = Lerp(0.26, 0.36, Rnd(20.0));
        const double LinearW = Lerp(1.5, 2.8, Rnd(21.0));
        size = BirthW + GrowW * (1.0 - FMath::Exp(-Ta / TauW)) + LinearW * Ta;

        const double Life = Delay + Lerp(3.05, 3.93, Rnd(22.0));
        const double Hold = Lerp(0.08, 0.16, Rnd(23.0));
        const double PeakA = Lerp(0.58, 0.79, Rnd(24.0));
        const double DecayPow = Lerp(1.26, 1.58, Rnd(25.0));
        const double U = Clamp01((Ta - Hold) / (Life - Delay - Hold));
        opacity = PeakA * Smooth(0.0, 0.055, Ta) * FMath::Pow(1.0 - U, DecayPow);

        // Linear-light soot: charcoal body with a short, hot umber cast early in the event.
        const double Cool = FMath::Exp(-Ta * Lerp(2.3, 3.8, Rnd(26.0)));
        const double HeatAmt = Lerp(0.45, 1.0, Rnd(27.0));
        const double Base = Lerp(0.024, 0.043, Rnd(28.0));
        const double Tint = Rnd(29.0);
        const double Hot = Cool * HeatAmt;
        const double R = Base * (1.02 + 0.04 * Tint) + Hot * (0.060 + 0.022 * Rnd(30.0));
        const double G = Base * (0.96 + 0.04 * Tint) + Hot * (0.027 + 0.013 * Rnd(31.0));
        const double B = Base * (0.90 + 0.07 * Tint) + Hot * (0.009 + 0.006 * Rnd(32.0));
        color = FLinearColor(static_cast<float>(ClampD(R, 0.0, 0.20)), static_cast<float>(ClampD(G, 0.0, 0.20)), static_cast<float>(ClampD(B, 0.0, 0.20)), 1.0f);

        const double Omega = Lerp(-30.0, 30.0, Rnd(33.0));
        roll = Wrap360(spin + Omega * Ta);
        return;
    }

    // 56 pale plaster-dust cards. Roles are sampled in-card so the ensemble has dense runners,
    // a few slow translucent veils, and short-lived coarse ejecta.
    const double Role = Rnd(1.0);

    if (Role < 0.66)
    {
        // Coarse dust streams sliding down the wall face from the lower lip of the break.
        const double Delay = 0.075 * Rnd(2.0);
        const double Ta = age - Delay;
        if (Ta <= 0.0)
        {
            return;
        }

        const double Theta = Pi + Pi * Rnd(3.0);
        const double LipR = Lerp(4.0, 11.0, Rnd(4.0));
        const double Y0 = LipR * FMath::Cos(Theta);
        const double Z0 = LipR * FMath::Sin(Theta) - Lerp(0.8, 2.0, Rnd(5.0));
        const double Side = Y0 / LipR;

        const double TauOut = Lerp(0.10, 0.18, Rnd(8.0));
        const double Out = Lerp(0.8, 1.6, Rnd(6.0)) + Lerp(1.5, 5.0, Rnd(7.0)) * (1.0 - FMath::Exp(-Ta / TauOut)) + Lerp(0.5, 2.2, Rnd(9.0)) * Ta;
        const double VY = Side * Lerp(2.0, 8.0, Rnd(10.0)) + Lerp(-2.0, 2.0, Rnd(11.0)) + 1.5 * Dx;

        // Drag model: a small downward launch relaxes toward a size-dependent terminal speed.
        const double V0 = Lerp(4.0, 16.0, Rnd(12.0)) + 2.0 * Dz;
        const double VT = Lerp(20.0, 46.0, Rnd(13.0)) + 6.0 * Dz;
        const double TauFall = Lerp(0.16, 0.30, Rnd(14.0));
        const double Fall = VT * Ta + (V0 - VT) * TauFall * (1.0 - FMath::Exp(-Ta / TauFall));

        const double WEnv = (1.0 - FMath::Exp(-Ta / 0.45)) * (0.50 + 0.30 * Ta);
        const double WAmpY = Lerp(1.2, 4.2, Rnd(15.0));
        const double WAmpZ = Lerp(0.5, 1.8, Rnd(16.0));
        const double WFreq = Lerp(1.6, 3.6, Rnd(17.0));
        const double Phase = TwoPi * Rnd(18.0);
        const double WobY = WAmpY * WEnv * (FMath::Sin(WFreq * Ta + Phase) + 0.30 * FMath::Sin(2.03 * WFreq * Ta + 1.41 * Phase));
        const double WobZ = WAmpZ * WEnv * (FMath::Cos(0.91 * WFreq * Ta + 1.17 * Phase) + 0.24 * FMath::Sin(1.87 * WFreq * Ta + 0.69 * Phase));

        offset.X = -(Out + 0.10 * WobY);
        offset.Y = Y0 + VY * Ta + WobY;
        offset.Z = Z0 - Fall + WobZ;

        const double BirthW = Lerp(4.0, 9.0, Rnd(19.0));
        const double GrowW = Lerp(6.0, 14.0, Rnd(20.0));
        const double TauW = Lerp(0.22, 0.45, Rnd(21.0));
        const double LinearW = Lerp(0.6, 1.6, Rnd(22.0));
        size = BirthW + GrowW * (1.0 - FMath::Exp(-Ta / TauW)) + LinearW * Ta;

        const double Life = Delay + Lerp(3.00, 3.86, Rnd(23.0));
        const double Hold = Lerp(0.08, 0.18, Rnd(24.0));
        const double PeakA = Lerp(0.22, 0.46, Rnd(25.0));
        const double DecayPow = Lerp(1.15, 1.48, Rnd(26.0));
        const double U = Clamp01((Ta - Hold) / (Life - Delay - Hold));
        opacity = PeakA * Smooth(0.0, 0.065, Ta) * FMath::Pow(1.0 - U, DecayPow);

        const double Shade = Lerp(0.64, 0.88, Rnd(27.0));
        const double Hue = Lerp(0.0, 1.0, Rnd(28.0));
        const double R = Shade * (1.00 + 0.020 * Hue);
        const double G = Shade * (0.975 + 0.012 * Hue);
        const double B = Shade * (0.925 + 0.030 * Hue);
        color = FLinearColor(static_cast<float>(ClampD(R, 0.0, 0.94)), static_cast<float>(ClampD(G, 0.0, 0.94)), static_cast<float>(ClampD(B, 0.0, 0.94)), 1.0f);

        const double Omega = Lerp(-18.0, 18.0, Rnd(29.0));
        roll = Wrap360(spin + Omega * Ta);
        return;
    }

    if (Role < 0.88)
    {
        // Fine, pale haze: larger, gentler cards that linger and disperse as soft chalky veils.
        const double Delay = 0.065 * Rnd(30.0);
        const double Ta = age - Delay;
        if (Ta <= 0.0)
        {
            return;
        }

        const double Theta = Pi + Pi * Rnd(31.0);
        const double LipR = Lerp(5.0, 12.0, Rnd(32.0));
        const double Y0 = LipR * FMath::Cos(Theta);
        const double Z0 = LipR * FMath::Sin(Theta) - Lerp(2.0, 4.0, Rnd(33.0));
        const double Side = Y0 / LipR;

        const double TauOut = Lerp(0.20, 0.30, Rnd(36.0));
        const double Out = Lerp(1.2, 2.8, Rnd(34.0)) + Lerp(3.0, 7.5, Rnd(35.0)) * (1.0 - FMath::Exp(-Ta / TauOut)) + Lerp(1.0, 3.0, Rnd(37.0)) * Ta;
        const double VY = Side * Lerp(3.0, 9.0, Rnd(38.0)) + Lerp(-2.5, 2.5, Rnd(39.0)) + 2.0 * Dx;

        const double V0 = Lerp(3.0, 10.0, Rnd(40.0));
        const double VT = Lerp(20.0, 34.0, Rnd(41.0)) + 4.0 * Dz;
        const double TauFall = Lerp(0.22, 0.34, Rnd(42.0));
        const double Fall = VT * Ta + (V0 - VT) * TauFall * (1.0 - FMath::Exp(-Ta / TauFall));

        const double WEnv = (1.0 - FMath::Exp(-Ta / 0.65)) * (0.45 + 0.16 * Ta);
        const double WAmpY = Lerp(2.0, 6.0, Rnd(43.0));
        const double WAmpZ = Lerp(0.8, 2.8, Rnd(44.0));
        const double WFreq = Lerp(1.3, 2.9, Rnd(45.0));
        const double Phase = TwoPi * Rnd(46.0);
        const double WobY = WAmpY * WEnv * (FMath::Sin(WFreq * Ta + Phase) + 0.28 * FMath::Sin(1.93 * WFreq * Ta + 1.27 * Phase));
        const double WobZ = WAmpZ * WEnv * (FMath::Cos(0.83 * WFreq * Ta + 1.09 * Phase) + 0.22 * FMath::Sin(1.71 * WFreq * Ta + 0.81 * Phase));

        offset.X = -(Out + 0.12 * WobY);
        offset.Y = Y0 + VY * Ta + WobY;
        offset.Z = Z0 - Fall + WobZ;

        const double BirthW = Lerp(8.0, 14.0, Rnd(47.0));
        const double GrowW = Lerp(10.0, 18.0, Rnd(48.0));
        const double TauW = Lerp(0.32, 0.50, Rnd(49.0));
        const double LinearW = Lerp(0.8, 1.6, Rnd(50.0));
        size = BirthW + GrowW * (1.0 - FMath::Exp(-Ta / TauW)) + LinearW * Ta;

        const double Life = Delay + Lerp(3.15, 3.90, Rnd(51.0));
        const double Hold = Lerp(0.10, 0.22, Rnd(52.0));
        const double PeakA = Lerp(0.11, 0.23, Rnd(53.0));
        const double DecayPow = Lerp(1.12, 1.45, Rnd(54.0));
        const double U = Clamp01((Ta - Hold) / (Life - Delay - Hold));
        opacity = PeakA * Smooth(0.0, 0.09, Ta) * FMath::Pow(1.0 - U, DecayPow);

        const double Shade = Lerp(0.77, 0.92, Rnd(55.0));
        const double Hue = Lerp(0.0, 1.0, Rnd(56.0));
        const double R = Shade * (1.000 + 0.012 * Hue);
        const double G = Shade * (0.982 + 0.010 * Hue);
        const double B = Shade * (0.940 + 0.020 * Hue);
        color = FLinearColor(static_cast<float>(ClampD(R, 0.0, 0.96)), static_cast<float>(ClampD(G, 0.0, 0.96)), static_cast<float>(ClampD(B, 0.0, 0.96)), 1.0f);

        const double Omega = Lerp(-11.0, 11.0, Rnd(57.0));
        roll = Wrap360(spin + Omega * Ta);
        return;
    }

    // Short-lived coarse spall. Every fleck is gone before 1.5 s, leaving the breach readable.
    {
        const double Delay = 0.025 * Rnd(60.0);
        const double Ta = age - Delay;
        if (Ta <= 0.0)
        {
            return;
        }

        const double Theta = Pi + Pi * Rnd(61.0);
        const double LipR = Lerp(3.0, 9.0, Rnd(62.0));
        const double Y0 = LipR * FMath::Cos(Theta);
        const double Z0 = LipR * 0.8 * FMath::Sin(Theta) - Lerp(0.5, 1.8, Rnd(63.0));
        const double Side = Y0 / LipR;

        const double TauOut = Lerp(0.07, 0.11, Rnd(66.0));
        const double Out = Lerp(1.0, 2.2, Rnd(64.0)) + Lerp(5.0, 12.0, Rnd(65.0)) * (1.0 - FMath::Exp(-Ta / TauOut)) + Lerp(1.5, 4.0, Rnd(67.0)) * Ta;
        const double VY = Side * Lerp(3.0, 14.0, Rnd(68.0)) + Lerp(-4.0, 4.0, Rnd(69.0)) + 2.0 * Dx;

        const double V0 = Lerp(22.0, 42.0, Rnd(70.0)) + 4.0 * Dz;
        const double VT = Lerp(55.0, 82.0, Rnd(71.0)) + 5.0 * Dz;
        const double TauFall = Lerp(0.18, 0.34, Rnd(72.0));
        const double Fall = VT * Ta + (V0 - VT) * TauFall * (1.0 - FMath::Exp(-Ta / TauFall));

        const double WEnv = (1.0 - FMath::Exp(-Ta / 0.16)) * (0.40 + 0.45 * Ta);
        const double WAmpY = Lerp(0.3, 1.2, Rnd(73.0));
        const double WFreq = Lerp(5.0, 11.0, Rnd(74.0));
        const double Phase = TwoPi * Rnd(75.0);
        const double WobY = WAmpY * WEnv * FMath::Sin(WFreq * Ta + Phase);

        offset.X = -(Out + 0.08 * WobY);
        offset.Y = Y0 + VY * Ta + WobY;
        offset.Z = Z0 - Fall;

        const double BirthW = Lerp(2.4, 6.5, Rnd(76.0));
        const double GrowW = Lerp(2.0, 6.0, Rnd(77.0));
        const double TauW = Lerp(0.14, 0.24, Rnd(78.0));
        const double LinearW = Lerp(0.35, 0.75, Rnd(79.0));
        size = BirthW + GrowW * (1.0 - FMath::Exp(-Ta / TauW)) + LinearW * Ta;

        const double Life = Delay + Lerp(0.70, 1.34, Rnd(80.0));
        const double Hold = Lerp(0.03, 0.07, Rnd(81.0));
        const double PeakA = Lerp(0.30, 0.56, Rnd(82.0));
        const double DecayPow = Lerp(1.15, 1.35, Rnd(83.0));
        const double U = Clamp01((Ta - Hold) / (Life - Delay - Hold));
        opacity = PeakA * Smooth(0.0, 0.035, Ta) * FMath::Pow(1.0 - U, DecayPow);

        const double Shade = Lerp(0.50, 0.76, Rnd(84.0));
        const double Tint = Rnd(85.0);
        const double R = Shade * (1.00 + 0.020 * Tint);
        const double G = Shade * (0.970 + 0.015 * Tint);
        const double B = Shade * (0.910 + 0.035 * Tint);
        color = FLinearColor(static_cast<float>(ClampD(R, 0.0, 0.90)), static_cast<float>(ClampD(G, 0.0, 0.90)), static_cast<float>(ClampD(B, 0.0, 0.90)), 1.0f);

        const double Omega = Lerp(-110.0, 110.0, Rnd(86.0));
        roll = Wrap360(spin + Omega * Ta);
    }
}
