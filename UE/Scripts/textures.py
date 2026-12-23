"""Import source textures with local metadata only. Run by build.py in a UE commandlet."""
import os
import unreal as ue
dest='/Game/Look'
folder=os.path.join(ue.Paths.project_dir(),'Scripts')
files=('Ashlar','Blaze','Coal','Crown','Dust','Grain','Light','Limestone','Roll')
tasks=[]
for name in files:
    path=os.path.join(folder,name+'.png')
    task=ue.AssetImportTask()
    for key,value in {'filename':path, 'destination_path':dest, 'automated':True,
                      'replace_existing':True, 'save':True}.items():
        task.set_editor_property(key,value)
    tasks.append(task)
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for name in files:
    assert ue.load_asset(dest+'/'+name) is not None, name
for mat in ('Blaze','Bough','Coal','Drawing','Dust','Envelope','Light','Radiant','Roll','Rubble','Surface','BatchBlaze','BatchDust','BatchLight','BatchRoll','CinderFlow','ContactMist'):
    assert ue.load_asset(dest+'/M_'+mat), mat
ue.log('CAMPUS_TEXTURES_READY')
