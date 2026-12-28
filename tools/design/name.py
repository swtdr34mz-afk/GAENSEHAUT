"""the name on the cover: raised letters of burnished gold, written as in the oldest bibles (uncial). Chosen by the owner out of four"""
def name(G,y=917.):
    bpy,P,sc=[G[k] for k in('bpy','P','sc')];import os
    leaf=G['gold']('leaf',.27,(1.,.76,.40),.30,12);b_=leaf.node_tree.nodes['Principled BSDF'];b_.inputs['Emission Color'].default_value=(1.,.55,.20,1);b_.inputs['Emission Strength'].default_value=.17
    def word(s,font,size,x,y,z=.012,fat=0.,deep=.016,track=1.,align='CENTER',mat=leaf):
        c=bpy.data.curves.new('n','FONT');c.font=bpy.data.fonts.load(os.path.abspath(f'fonts/{font}.ttf'));c.body=s;c.size=size/100;c.extrude=deep;c.offset=fat;c.bevel_depth=.0125;c.bevel_resolution=4;c.resolution_u=20;c.space_character=track;c.align_x=align;c.materials.append(mat);o=bpy.data.objects.new('n',c);o.location=P(x,y,z);sc.collection.objects.link(o);bpy.context.view_layer.update();return o,o.dimensions.x*100
    word('GÄNSEHAUT','uncial-antiqua',45,750,y,track=1.04)
