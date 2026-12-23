#pragma once
#include "CoreMinimal.h"

static bool SLHull7(const TArray<FVector>& points, TArray<FVector>& hull)
{
    auto reject = [&hull]() -> bool
    {
        hull.Reset();
        return false;
    };

    const int32 sourcecount = points.Num();
    if (sourcecount < 3)
    {
        return reject();
    }

    TArray<FVector> cloud;
    cloud.Reserve(sourcecount);
    for (int32 i = 0; i < sourcecount; ++i)
    {
        const FVector& p = points[i];
        if (!FMath::IsFinite(p.X) || !FMath::IsFinite(p.Y) || !FMath::IsFinite(p.Z))
        {
            return reject();
        }
        cloud.Add(p);
    }

    cloud.Sort([](const FVector& a, const FVector& b) -> bool
    {
        if (a.X != b.X)
        {
            return a.X < b.X;
        }
        if (a.Y != b.Y)
        {
            return a.Y < b.Y;
        }
        return a.Z < b.Z;
    });

    int32 uniq = 0;
    for (int32 i = 0; i < cloud.Num(); ++i)
    {
        const FVector& p = cloud[i];
        if (uniq == 0)
        {
            cloud[uniq++] = p;
            continue;
        }
        const FVector& q = cloud[uniq - 1];
        if (p.X != q.X || p.Y != q.Y || p.Z != q.Z)
        {
            cloud[uniq++] = p;
        }
    }
    cloud.SetNum(uniq);
    if (uniq < 3)
    {
        return reject();
    }

    // Principal coordinates give a tilt-independent frame for sheets and needles.
    FVector mean(0.0, 0.0, 0.0);
    for (const FVector& p : cloud)
    {
        mean += p;
    }
    mean /= static_cast<double>(cloud.Num());

    double cov[3][3] = {{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}};
    for (const FVector& p : cloud)
    {
        const double dx = p.X - mean.X;
        const double dy = p.Y - mean.Y;
        const double dz = p.Z - mean.Z;
        cov[0][0] += dx * dx;
        cov[0][1] += dx * dy;
        cov[0][2] += dx * dz;
        cov[1][1] += dy * dy;
        cov[1][2] += dy * dz;
        cov[2][2] += dz * dz;
    }
    cov[1][0] = cov[0][1];
    cov[2][0] = cov[0][2];
    cov[2][1] = cov[1][2];

    // Max-pivot Jacobi eigen-decomposition of the symmetric covariance.
    double vec[3][3] = {{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}};
    for (int32 sweep = 0; sweep < 24; ++sweep)
    {
        int32 pivot = 0;
        int32 other = 1;
        double largest = FMath::Abs(cov[0][1]);
        double trial = FMath::Abs(cov[0][2]);
        if (trial > largest)
        {
            largest = trial;
            pivot = 0;
            other = 2;
        }
        trial = FMath::Abs(cov[1][2]);
        if (trial > largest)
        {
            largest = trial;
            pivot = 1;
            other = 2;
        }
        const double diagscale = FMath::Abs(cov[0][0]) + FMath::Abs(cov[1][1]) + FMath::Abs(cov[2][2]);
        if (!(largest > diagscale * 1.0e-15))
        {
            break;
        }

        const double angle = 0.5 * FMath::Atan2(2.0 * cov[pivot][other], cov[other][other] - cov[pivot][pivot]);
        const double cs = FMath::Cos(angle);
        const double sn = FMath::Sin(angle);
        const double app = cov[pivot][pivot];
        const double aqq = cov[other][other];
        const double apq = cov[pivot][other];
        for (int32 k = 0; k < 3; ++k)
        {
            if (k != pivot && k != other)
            {
                const double akp = cov[k][pivot];
                const double akq = cov[k][other];
                cov[k][pivot] = cs * akp - sn * akq;
                cov[pivot][k] = cov[k][pivot];
                cov[k][other] = sn * akp + cs * akq;
                cov[other][k] = cov[k][other];
            }
        }
        cov[pivot][pivot] = cs * cs * app - 2.0 * cs * sn * apq + sn * sn * aqq;
        cov[other][other] = sn * sn * app + 2.0 * cs * sn * apq + cs * cs * aqq;
        cov[pivot][other] = 0.0;
        cov[other][pivot] = 0.0;
        for (int32 k = 0; k < 3; ++k)
        {
            const double vkp = vec[k][pivot];
            const double vkq = vec[k][other];
            vec[k][pivot] = cs * vkp - sn * vkq;
            vec[k][other] = sn * vkp + cs * vkq;
        }
    }

    double lam[3] = {cov[0][0], cov[1][1], cov[2][2]};
    for (int32 i = 0; i < 2; ++i)
    {
        int32 top = i;
        for (int32 k = i + 1; k < 3; ++k)
        {
            if (lam[k] > lam[top])
            {
                top = k;
            }
        }
        if (top != i)
        {
            const double tl = lam[i];
            lam[i] = lam[top];
            lam[top] = tl;
            for (int32 row = 0; row < 3; ++row)
            {
                const double tv = vec[row][i];
                vec[row][i] = vec[row][top];
                vec[row][top] = tv;
            }
        }
    }

    FVector axes[3];
    for (int32 k = 0; k < 3; ++k)
    {
        const double len = FMath::Sqrt(vec[0][k] * vec[0][k] + vec[1][k] * vec[1][k] + vec[2][k] * vec[2][k]);
        if (!(len > 0.0))
        {
            return reject();
        }
        axes[k] = FVector(vec[0][k] / len, vec[1][k] / len, vec[2][k] / len);
    }
    if (FVector::DotProduct(FVector::CrossProduct(axes[0], axes[1]), axes[2]) < 0.0)
    {
        axes[2] = -axes[2];
    }

    double lo[3];
    double hi[3];
    for (int32 k = 0; k < 3; ++k)
    {
        const double u = FVector::DotProduct(cloud[0] - mean, axes[k]);
        lo[k] = u;
        hi[k] = u;
    }
    for (int32 i = 1; i < cloud.Num(); ++i)
    {
        const FVector d = cloud[i] - mean;
        for (int32 k = 0; k < 3; ++k)
        {
            const double u = FVector::DotProduct(d, axes[k]);
            if (u < lo[k])
            {
                lo[k] = u;
            }
            if (u > hi[k])
            {
                hi[k] = u;
            }
        }
    }

    double mid[3];
    double ext[3];
    for (int32 k = 0; k < 3; ++k)
    {
        mid[k] = 0.5 * (lo[k] + hi[k]);
        ext[k] = hi[k] - lo[k];
    }
    double span = FMath::Max(ext[0], FMath::Max(ext[1], ext[2]));
    if (!(span > 0.0) || !FMath::IsFinite(span) || !(ext[0] > 0.0) || ext[1] <= span * 1.0e-9)
    {
        return reject();
    }
    const FVector origin = mean + axes[0] * mid[0] + axes[1] * mid[1] + axes[2] * mid[2];
    const double target = 4.25; // Four-centimetre minimum plus a small inset/numeric margin.

    // A nearly flat cloud becomes an extruded silhouette.  Its in-plane corners
    // are retained; only the normal is filled to at least four centimetres.
    if (ext[2] <= span * 1.0e-5)
    {
        struct flat
        {
            double x;
            double y;
        };

        TArray<flat> flatpts;
        flatpts.Reserve(cloud.Num());
        for (const FVector& p : cloud)
        {
            const FVector d = p - origin;
            flatpts.Add(flat{FVector::DotProduct(d, axes[0]), FVector::DotProduct(d, axes[1])});
        }
        flatpts.Sort([](const flat& a, const flat& b) -> bool
        {
            if (a.x != b.x)
            {
                return a.x < b.x;
            }
            return a.y < b.y;
        });

        int32 uniq2 = 0;
        const double welde = span * 1.0e-6;
        const double weld2 = welde * welde;
        for (int32 i = 0; i < flatpts.Num(); ++i)
        {
            const flat& p = flatpts[i];
            bool keep = uniq2 == 0;
            if (!keep)
            {
                const double dx = p.x - flatpts[uniq2 - 1].x;
                const double dy = p.y - flatpts[uniq2 - 1].y;
                keep = dx * dx + dy * dy > weld2;
            }
            if (keep)
            {
                flatpts[uniq2++] = p;
            }
        }
        flatpts.SetNum(uniq2);
        if (uniq2 < 3)
        {
            return reject();
        }

        TArray<flat> ring;
        ring.Reserve(uniq2 * 2);
        const double crosseps = span * span * 1.0e-12;
        for (int32 i = 0; i < uniq2; ++i)
        {
            const flat& p = flatpts[i];
            while (ring.Num() >= 2)
            {
                const flat& a = ring[ring.Num() - 2];
                const flat& b = ring[ring.Num() - 1];
                const double turn = (b.x - a.x) * (p.y - b.y) - (b.y - a.y) * (p.x - b.x);
                if (turn > crosseps)
                {
                    break;
                }
                ring.Pop();
            }
            ring.Add(p);
        }
        const int32 threshold = ring.Num() + 1;
        for (int32 i = uniq2 - 2; i >= 0; --i)
        {
            const flat& p = flatpts[i];
            while (ring.Num() >= threshold)
            {
                const flat& a = ring[ring.Num() - 2];
                const flat& b = ring[ring.Num() - 1];
                const double turn = (b.x - a.x) * (p.y - b.y) - (b.y - a.y) * (p.x - b.x);
                if (turn > crosseps)
                {
                    break;
                }
                ring.Pop();
            }
            ring.Add(p);
        }
        ring.Pop();
        if (ring.Num() < 3)
        {
            return reject();
        }

        constexpr int32 maxoutline = 14;
        TArray<int32> chosen;
        const int32 ringsize = ring.Num();
        if (ringsize <= maxoutline)
        {
            chosen.Reserve(ringsize);
            for (int32 i = 0; i < ringsize; ++i)
            {
                chosen.Add(i);
            }
        }
        else
        {
            chosen.Reserve(maxoutline);
            TArray<uint8> picked;
            picked.SetNumZeroed(ringsize);
            int32 ixlo = 0;
            int32 ixhi = 0;
            int32 iylo = 0;
            int32 iyhi = 0;
            for (int32 i = 1; i < ringsize; ++i)
            {
                if (ring[i].x < ring[ixlo].x)
                {
                    ixlo = i;
                }
                if (ring[i].x > ring[ixhi].x)
                {
                    ixhi = i;
                }
                if (ring[i].y < ring[iylo].y)
                {
                    iylo = i;
                }
                if (ring[i].y > ring[iyhi].y)
                {
                    iyhi = i;
                }
            }
            auto pick = [&picked, &chosen](int32 idx) -> void
            {
                if (picked[idx] == 0)
                {
                    picked[idx] = 1;
                    chosen.Add(idx);
                }
            };
            pick(ixlo);
            pick(ixhi);
            pick(iylo);
            pick(iyhi);
            for (int32 i = 0; chosen.Num() < 3 && i < ringsize; ++i)
            {
                pick(i);
            }

            // Fill the largest missing cap repeatedly.  This favours pronounced
            // original corners instead of evenly resampling a smooth contour.
            while (chosen.Num() < maxoutline)
            {
                int32 anchor = chosen[0];
                for (int32 idx : chosen)
                {
                    if (idx < anchor)
                    {
                        anchor = idx;
                    }
                }
                int32 bestidx = -1;
                double bestarea = -1.0;
                int32 a = anchor;
                do
                {
                    int32 b = (a + 1) % ringsize;
                    while (picked[b] == 0)
                    {
                        b = (b + 1) % ringsize;
                    }
                    int32 j = (a + 1) % ringsize;
                    while (j != b)
                    {
                        const double ux = ring[j].x - ring[a].x;
                        const double uy = ring[j].y - ring[a].y;
                        const double wx = ring[b].x - ring[a].x;
                        const double wy = ring[b].y - ring[a].y;
                        const double area = FMath::Abs(ux * wy - uy * wx);
                        if (area > bestarea || (area == bestarea && (bestidx < 0 || j < bestidx)))
                        {
                            bestarea = area;
                            bestidx = j;
                        }
                        j = (j + 1) % ringsize;
                    }
                    a = b;
                } while (a != anchor);
                if (bestidx < 0)
                {
                    break;
                }
                picked[bestidx] = 1;
                chosen.Add(bestidx);
            }
            chosen.Sort();
        }

        TArray<FVector> out;
        out.Reserve(chosen.Num() * 2);
        const double half = FMath::Max(target * 0.5, ext[2] * 0.5);
        for (int32 idx : chosen)
        {
            const flat& q = ring[idx];
            const FVector line = origin + axes[0] * q.x + axes[1] * q.y;
            out.Add(line + axes[2] * half);
            out.Add(line - axes[2] * half);
        }
        hull = MoveTemp(out);
        return true;
    }

    // Expand only deficient principal extents, about the same centre.  The long
    // direction is never rescaled to match the short ones.
    double factor[3] = {1.0, 1.0, 1.0};
    bool anypad = false;
    for (int32 k = 0; k < 3; ++k)
    {
        if (ext[k] < target)
        {
            if (!(ext[k] > 0.0))
            {
                return reject();
            }
            factor[k] = target / ext[k];
            if (!FMath::IsFinite(factor[k]))
            {
                return reject();
            }
            anypad = true;
        }
    }
    if (anypad)
    {
        for (FVector& p : cloud)
        {
            FVector shift(0.0, 0.0, 0.0);
            for (int32 k = 0; k < 3; ++k)
            {
                if (factor[k] != 1.0)
                {
                    const double u = FVector::DotProduct(p - origin, axes[k]);
                    shift += axes[k] * (u * (factor[k] - 1.0));
                }
            }
            p += shift;
        }
        span = FMath::Max(span, target);
    }

    // Start with a well-spread tetrahedron plus the expanded-axis extrema, then
    // add the worst plane-protruding original vertex until the budget is used.
    constexpr int32 maxpoints = 28;
    TArray<int32> chosen;
    chosen.Reserve(maxpoints);
    TArray<uint8> marked;
    marked.SetNumZeroed(cloud.Num());
    auto addindex = [&chosen, &marked](int32 idx) -> void
    {
        if (marked[idx] == 0)
        {
            marked[idx] = 1;
            chosen.Add(idx);
        }
    };

    const int32 n = cloud.Num();
    const int32 i0 = 0;
    int32 i1 = 1;
    double bestd = -1.0;
    for (int32 i = 1; i < n; ++i)
    {
        const FVector d = cloud[i] - cloud[i0];
        const double d2 = d.SizeSquared();
        if (d2 > bestd)
        {
            bestd = d2;
            i1 = i;
        }
    }
    const FVector edge = cloud[i1] - cloud[i0];
    int32 i2 = -1;
    double besta = -1.0;
    for (int32 i = 0; i < n; ++i)
    {
        const FVector cr = FVector::CrossProduct(edge, cloud[i] - cloud[i0]);
        const double a2 = cr.SizeSquared();
        if (a2 > besta)
        {
            besta = a2;
            i2 = i;
        }
    }
    if (i2 < 0 || !(besta > 0.0))
    {
        return reject();
    }
    const FVector normal0 = FVector::CrossProduct(edge, cloud[i2] - cloud[i0]);
    int32 i3 = -1;
    double bestvol = -1.0;
    for (int32 i = 0; i < n; ++i)
    {
        const double vol = FMath::Abs(FVector::DotProduct(normal0, cloud[i] - cloud[i0]));
        if (vol > bestvol)
        {
            bestvol = vol;
            i3 = i;
        }
    }
    if (i3 < 0 || !(bestvol > 0.0))
    {
        return reject();
    }
    addindex(i0);
    addindex(i1);
    addindex(i2);
    addindex(i3);
    for (int32 k = 0; k < 3; ++k)
    {
        // Thin/small extents get explicit support points.  Large extents are
        // left to the adaptive pass, which spends the budget on visible caps.
        if (factor[k] == 1.0 && ext[k] >= target * 3.0)
        {
            continue;
        }
        int32 ilo = 0;
        int32 ihi = 0;
        double vlo = FVector::DotProduct(cloud[0] - origin, axes[k]);
        double vhi = vlo;
        for (int32 i = 1; i < n; ++i)
        {
            const double u = FVector::DotProduct(cloud[i] - origin, axes[k]);
            if (u < vlo)
            {
                vlo = u;
                ilo = i;
            }
            if (u > vhi)
            {
                vhi = u;
                ihi = i;
            }
        }
        addindex(ilo);
        addindex(ihi);
    }

    struct facet
    {
        FVector normal;
        double offset;
    };
    const double planeeps = span * 1.0e-9;
    const double covereps = span * 1.0e-7;
    const double crossskip = span * span * 1.0e-14;
    while (chosen.Num() < maxpoints)
    {
        const int32 m = chosen.Num();
        TArray<FVector> sel;
        sel.Reserve(m);
        for (int32 i = 0; i < m; ++i)
        {
            sel.Add(cloud[chosen[i]]);
        }
        const FVector ref = sel[0];

        TArray<facet> faces;
        faces.Reserve(64);
        for (int32 i = 0; i < m - 2; ++i)
        {
            for (int32 j = i + 1; j < m - 1; ++j)
            {
                for (int32 k = j + 1; k < m; ++k)
                {
                    FVector normal = FVector::CrossProduct(sel[j] - sel[i], sel[k] - sel[i]);
                    const double nl = normal.Size();
                    if (!(nl > crossskip))
                    {
                        continue;
                    }
                    normal *= 1.0 / nl;
                    double low = 0.0;
                    double high = 0.0;
                    for (int32 l = 0; l < m; ++l)
                    {
                        const double side = FVector::DotProduct(normal, sel[l] - sel[i]);
                        if (side < low)
                        {
                            low = side;
                        }
                        if (side > high)
                        {
                            high = side;
                        }
                    }
                    FVector outward;
                    if (high <= planeeps)
                    {
                        outward = normal;
                    }
                    else if (low >= -planeeps)
                    {
                        outward = normal * -1.0;
                    }
                    else
                    {
                        continue;
                    }
                    const double offset = FVector::DotProduct(outward, sel[i] - ref);
                    bool known = false;
                    for (int32 fi = 0; fi < faces.Num(); ++fi)
                    {
                        const facet& f = faces[fi];
                        if (FVector::DotProduct(f.normal, outward) > 1.0 - 1.0e-9 &&
                            FMath::Abs(f.offset - offset) <= planeeps * 4.0)
                        {
                            known = true;
                            break;
                        }
                    }
                    if (!known)
                    {
                        faces.Add(facet{outward, offset});
                    }
                }
            }
        }
        if (faces.Num() < 4)
        {
            return reject();
        }

        double bestv = -1.0e300;
        int32 bestidx = -1;
        for (int32 i = 0; i < n; ++i)
        {
            if (marked[i] != 0)
            {
                continue;
            }
            const FVector d = cloud[i] - ref;
            double worst = -1.0e300;
            for (int32 fi = 0; fi < faces.Num(); ++fi)
            {
                const facet& f = faces[fi];
                const double side = FVector::DotProduct(f.normal, d) - f.offset;
                if (side > worst)
                {
                    worst = side;
                }
            }
            if (worst > bestv)
            {
                bestv = worst;
                bestidx = i;
            }
        }
        if (bestidx < 0 || bestv <= covereps)
        {
            break;
        }
        marked[bestidx] = 1;
        chosen.Add(bestidx);
    }

    TArray<FVector> out;
    out.Reserve(chosen.Num());
    for (int32 idx : chosen)
    {
        out.Add(cloud[idx]);
    }
    out.Sort([](const FVector& a, const FVector& b) -> bool
    {
        if (a.X != b.X)
        {
            return a.X < b.X;
        }
        if (a.Y != b.Y)
        {
            return a.Y < b.Y;
        }
        return a.Z < b.Z;
    });
    hull = MoveTemp(out);
    return true;
}
