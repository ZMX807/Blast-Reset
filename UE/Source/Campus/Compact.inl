// A very long session can leave thousands of tiny convex bodies on the table.
// Represent adjoining resting chips as a single *cuttable* object. The first
// merge keeps their triangles, later generations can use a lower-detail hull.
void FTableau::Compact(){
 if(Series||Stock.Num()<=RestBudget||Time<NextCompact||Piles.IsEmpty())return;
 NextCompact=Time+.052;
 int start=(ClusterCursor++*61u)%uint32(Piles.Num());
 int pass=0,best=-1,weight=0;
 for(const auto& bin:Piles){
  if(pass++<start||bin.Value.Keys.Num()<2)continue;
  int score=bin.Value.Keys.Num();
  if(score>weight){best=bin.Key;weight=score;}
  if(pass>start+12)break;
 }
 if(best<0)return;
 auto& group=Piles[best];
 int made=0;
 auto busy=[&](int id){
  for(auto& fx:Bursts)if(!fx.Cut&&fx.Start>0&&fx.Spot.BodyID==id)return true;
  for(auto& e:RestoreRequests)if(e.Key==id)return true;
  return false;
 };
 int pressure=Stock.Num()-RestBudget;
 int quota=pressure>190?4:3;
 for(int j=group.Keys.Num()-1;j>0&&made<quota;j--){
  int tail=group.Keys[j];auto& b=Stock[tail];
  if(busy(tail))continue;
  int target=-1;double near=pressure>350?600.*600.:325.*325.;
  for(int k=0;k<j;k++){
   auto& a=Stock[group.Keys[k]];
   if(busy(group.Keys[k]))continue;
   auto bounds=a.WorldBox+b.WorldBox;
   double span=bounds.GetExtent().GetMax();
   if(span>(pressure>350?475.:331.))continue;
   double cost=V::DistSquared(a.WorldBox.GetCenter(),b.WorldBox.GetCenter())+.21*span*span;
   if(a.Family!=b.Family)cost*=1.8;
   if(cost<near){near=cost;target=k;}
  }
  if(target<0)continue;
  int id=group.Keys[target];auto& a=Stock[id];
  TArray<V> points=a.Shape,compact;points.Append(b.Shape);
  if(!SLHull7(points,compact)||compact.Num()<4)continue;
  auto& geo=a.Surface;
  int base=geo.Pt.Num();
  geo.Pt.Append(b.Surface.Pt);geo.Norm.Append(b.Surface.Norm);geo.Col.Append(b.Surface.Col);
  for(int ix:b.Surface.Ind)geo.Ind.Add(base+ix);
  if((geo.Ind.Num()>(Quality<2?525:1860)||pressure>450)&&LightHull(compact,geo,id))LODCount++;
  a.WorldBox=FBox(geo.Pt);a.Shape=MoveTemp(compact);
  a.Generation=FMath::Min(2,FMath::Min(a.Generation,b.Generation));a.Role=5;
  Stock.Remove(tail);group.Keys.RemoveAtSwap(j,1,EAllowShrinking::No);made++;Clustered++;
 }
 if(made)RebuildPile(best);
}
