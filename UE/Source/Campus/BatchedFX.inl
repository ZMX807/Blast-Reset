void FTableau::SetupSheet(FSheetSet& out,bool large){
 if(FParse::Param(FCommandLine::Get(),TEXT("SinglePuffs")))return;
 const TCHAR* names[]={TEXT("M_BatchDust"),TEXT("M_BatchLight"),TEXT("M_BatchBlaze"),TEXT("M_BatchRoll"),TEXT("M_BatchDust")};
 UMaterialInterface* materials[5]={};
 for(int i=0;i<5;i++){
  materials[i]=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Look/%s.%s"),names[i],names[i]));
  if(!materials[i])return;
 }
 const int small[]={50,56,19,13,50},big[]={202,16,58,58,202};
 for(int i=0;i<5;i++)out.Planes[i].Setup(NewMesh(materials[i]),i==4?0:i,large?big[i]:small[i]);
 out.Large=large;
 if(large){
  out.Planes[5].Setup(NewMesh(materials[3]),3,58);
  out.Planes[5].Draw->SetTranslucentSortPriority(1);
 }
 out.Enabled=true;
}
