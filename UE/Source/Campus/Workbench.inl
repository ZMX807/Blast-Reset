// A studio floor and a very thin illuminated reveal under the existing model.
// This scenery is outside the playable geometry and never participates in picking.
void FTableau::Workbench(){
 auto bounds=Houses[12].Bounds;
 TArray<V> points;TArray<C> colours;TArray<int> ids;
 auto quad=[&](V a,V b,V c,V d,C start,C end){
  int index=points.Num();points.Append({a,b,c,d});
  colours.Append({start,start,end,end});ids.Append({index,index+2,index+1,index,index+3,index+2});
 };
 auto band=[&](double span1,double height1,double span2,double height2,C a,C b){
  V mid=bounds.GetCenter();V size=bounds.GetExtent();
  auto at=[&](double dx,double dy,double s,double h){return V(mid.X+dx*(size.X+s),mid.Y+dy*(size.Y+s),h);};
  for(int side=0;side<4;side++){
   double x1=side==0||side==3?1.:-1.,y1=side<2?1.:-1.;
   double x2=side==0||side==1?-1.:1.,y2=side==0||side==3?1.:-1.;
   quad(at(x1,y1,span1,height1),at(x2,y2,span1,height1),at(x2,y2,span2,height2),at(x1,y1,span2,height2),a,b);
  }
 };
 auto line=[&](V start,V end,double width,C ink){
  V offset=(end-start).Cross(V::UpVector).GetSafeNormal()*(width*.5);
  quad(start-offset,end-offset,end+offset,start+offset,ink,ink);
 };
 C core(.016f,.027f,.042f),ink(.037f,.061f,.082f),light(.077f,.126f,.162f),brass(.72f,.446f,.174f);
 band(-18.,-76.,98.,-76.,light,ink);band(98.,-76.,116.,-93.,brass,brass);
 band(116.,-93.,116.,-146.,brass,brass*.58f);
 band(116.,-146.,116.,-633.,ink,core);band(116.,-633.,-10.,-734.,core,core);
 C base(.032f,.061f,.086f),mid(.053f,.093f,.128f),blue(.125f,.197f,.244f);
 band(-4.,-764.,274.,-764.,core,core*.75f);
 band(274.,-764.,2400.,-764.,core*.75f,base);
 band(2400.,-764.,10200.,-764.,base,mid);
 band(10200.,-764.,25300.,-764.,mid,blue);
 band(25300.,-764.,67500.,-764.,blue,C(.26f,.398f,.49f));
 band(67500.,-764.,201000.,-764.,C(.26f,.398f,.49f),C(.64f,.746f,.807f));
 // Dark matte visible through a cut in the uppermost layer of paving.
 V lo=bounds.Min,hi=bounds.Max;
 quad({lo.X,lo.Y,-704},{hi.X,lo.Y,-704},{hi.X,hi.Y,-704},{lo.X,hi.Y,-704},ink,ink);
 for(int k=0;k<=16;k++){
  double w=162.+k*83.;
  for(int sx:{-1,1})for(int sy:{-1,1}){
   V point(sx==1?hi.X:lo.X,sy==1?hi.Y:lo.Y,-69.);
   if(k==0)continue;
   C accent=k%5==0?brass:light;
   V a=point+V(-sx*w,sy*66.,0);
   line(a,a+V(0,-sy*(k%5==0?47:23),0),16.,accent);
  }
 }
 auto obj=NewMesh(Hot);
 Paint(obj,MoveTemp(points),MoveTemp(ids),MoveTemp(colours));
 if(ShotID!=1&&ShotID!=14)return;
 auto material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Drawing.M_Drawing"));
 if(!material)return;
 Drawing=UMaterialInstanceDynamic::Create(material,Stage);
 auto plan=NewMesh(Drawing);
 points.Reset();colours.Reset();ids.Reset();
 C chalk(.49f,.804f,.933f),plot(.115f,.223f,.284f),paper(.036f,.095f,.146f);
 quad({lo.X,lo.Y,.75},{hi.X,lo.Y,.75},{hi.X,hi.Y,.75},{lo.X,hi.Y,.75},paper,paper);
 for(double x=lo.X+670;x<hi.X-100;x+=1360.)line(V(x,lo.Y+170.,3.),V(x,hi.Y-170.,3.),18.,plot);
 for(double y=lo.Y+530;y<hi.Y-100;y+=1360.)line(V(lo.X+170.,y,3.),V(hi.X-170.,y,3.),18.,plot);
 for(auto& panel:Tiles)if(panel.Role==1&&panel.Core.Min.Z<=80.){
  V a=panel.Core.Min,b=panel.Core.Max;
  a.Z=b.Z=7.;
  if(b.X-a.X>b.Y-a.Y)b.Y=a.Y=(a.Y+b.Y)*.5;else b.X=a.X=(a.X+b.X)*.5;
  line(a,b,62.,panel.Tag==9?C(1.3f,.76f,.26f):chalk);
 }
 for(int id:{4,5,9,10,11,19,21,24,43}){
  auto box=Houses[id].Bounds;
  for(int x:{-1,1})for(int y:{-1,1}){
   V corner(x>0?box.Max.X+177.:box.Min.X-177.,y>0?box.Max.Y+177.:box.Min.Y-177.,9.);
   line(corner,corner-V(0,462*y,0),45.,brass);
   line(corner,corner-V(462*x,0,0),45.,brass);
  }
 }
 Paint(plan,MoveTemp(points),MoveTemp(ids),MoveTemp(colours));
}
