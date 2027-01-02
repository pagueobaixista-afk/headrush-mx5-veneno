-- MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
-- Starcz Comp: novo mapa do Knee (ate 15 = VCA). Acerta so os presets de banco SC 01..06 com valor antigo, e os de fabrica HAMMER e SPIT. Nao mexe em rig.
begin immediate;
update blocks set content=json_set(content,'$.data."Side Comp".children.Knee.value',16.88) where id='e84da824-583c-550a-a540-d3f60c921718' and round(json_extract(content,'$.data."Side Comp".children.Knee.value'),2) in (8.7,10);
update blocks set content=json_set(content,'$.data."Side Comp".children.Knee.value',19.81) where id='2511e1a8-3233-5ed6-a805-de109a2f7968' and round(json_extract(content,'$.data."Side Comp".children.Knee.value'),2) in (13.35,6);
update blocks set content=json_set(content,'$.data."Side Comp".children.Knee.value',6) where id='642bc0a9-6273-5d83-a256-61f94072dfb9' and round(json_extract(content,'$.data."Side Comp".children.Knee.value'),2) in (2.7,8);
update blocks set content=json_set(content,'$.data."Side Comp".children.Knee.value',23.83) where id='1d557a84-8a0b-5822-a0fd-34288467e1cc' and round(json_extract(content,'$.data."Side Comp".children.Knee.value'),2) in (19.8,6);
update blocks set content=json_set(content,'$.data."Side Comp".children.Knee.value',2) where id='a17df5b8-8677-5aba-a7fa-d874772db5d8' and round(json_extract(content,'$.data."Side Comp".children.Knee.value'),2) in (0.9,3);
update blocks set content=json_set(content,'$.data."Side Comp".children.Knee.value',28.13) where id='800b4ef0-fc49-5d96-ac49-539e80dc7ac4' and round(json_extract(content,'$.data."Side Comp".children.Knee.value'),2) in (26.7,12);
update blocks set content=json_set(content,'$.data."Side Comp".children.Knee.value',12) where type='SIDE COMP' and name='HAMMER' and round(json_extract(content,'$.data."Side Comp".children.Knee.value'),1)=30.0;
update blocks set content=json_set(content,'$.data."Side Comp".children.Knee.value',12) where type='SIDE COMP' and name='SPIT' and round(json_extract(content,'$.data."Side Comp".children.Knee.value'),1)=21.6;
insert or ignore into settings(id,name,value) values('5c0a1360-c0c0-4e51-9a11-5a7c2e000136','mx5_starcz_comp_v136','1');
commit;
