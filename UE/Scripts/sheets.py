"""Generate game-only particle batch materials for UE's local vertex factory."""
import unreal as u
E=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
dest='/Game/Look'
def node(kind,x,y,**fields):
 q=E.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
 for k,v in fields.items():q.set_editor_property(k,v)
 return q
def link(a,b,s='',t=''):
 assert E.connect_material_expressions(a,s,b,t),(s,t)
def multiply(a,b,x,y,sa='',sb=''):
 m=node('Multiply',x,y)
 link(a,m,sa,'A');link(b,m,sb,'B')
 return m
for key in ['Dust','Light','Blaze','Roll']:
 name='M_Batch'+key
 mat=u.load_asset(dest+'/'+name) if u.EditorAssetLibrary.does_asset_exist(dest+'/'+name) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
 E.delete_all_material_expressions(mat)
 mat.set_editor_property('two_sided',True)
 mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
 mat.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE if key=='Light' else u.BlendMode.BLEND_TRANSLUCENT)
 texture=u.load_asset(dest+'/'+key)
 assert texture
 def sample(slot,y):
  t=node('TextureSample',-1340,y,texture=texture)
  uv=node('TextureCoordinate',-1670,y,coordinate_index=slot)
  link(uv,t,'','UVs');return t
 a=sample(0,-350)
 extra=node('TextureCoordinate',-1400,590,coordinate_index=2)
 gain=node('ComponentMask',-1060,630,r=False,g=True,b=False,a=False)
 link(extra,gain)
 if key=='Roll':
  b=sample(1,150)
  phase=node('ComponentMask',-1060,475,r=True,g=False,b=False,a=False)
  link(extra,phase)
  def cross(out,y):
   f=node('LinearInterpolate',-820,y)
   link(a,f,out,'A');link(b,f,out,'B');link(phase,f,'','Alpha')
   return f
  chroma,alpha,channel,trans=cross('RGB',-310),cross('A',238),'',''
 else:
  chroma,alpha,channel,trans=a,a,'RGB','A'
 c=node('VertexColor',-670,-18)
 al=multiply(chroma,c,-444,-260,channel,'')
 light=multiply(al,gain,-215,-229)
 opacity=multiply(alpha,c,-340,168,trans,'A')
 assert E.connect_material_property(light,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 assert E.connect_material_property(opacity,'',u.MaterialProperty.MP_OPACITY)
 E.recompile_material(mat)
 assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
 u.log('BATCH_FX_READY '+name)
