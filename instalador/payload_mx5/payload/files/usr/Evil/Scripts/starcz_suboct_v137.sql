-- MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
-- Sub Octaver: volume dos presets nivelado em ~+2 dB (medido em 8 gravacoes de baixo) e preset novo Clean Sub. Preset com o volume mudado pelo usuario fica como esta. Nao mexe em rig.
begin immediate;
update blocks set content=json_set(content,'$.data."Multi Chorus".children.Rate.value',0.58) where id='58fefb18-907e-551a-8d19-79c349b17579' and round(json_extract(content,'$.data."Multi Chorus".children.Rate.value'),2)=1;
update blocks set content=json_set(content,'$.data."Multi Chorus".children.Rate.value',0.58) where id='d3f1b873-8855-5adf-a521-e022e4032f1f' and round(json_extract(content,'$.data."Multi Chorus".children.Rate.value'),2)=1;
update blocks set content=json_set(content,'$.data."Multi Chorus".children.Rate.value',0.51) where id='ef9890ae-50fd-51a3-b55f-0c95adb393ba' and round(json_extract(content,'$.data."Multi Chorus".children.Rate.value'),2)=1;
update blocks set content=json_set(content,'$.data."Multi Chorus".children.Rate.value',0.21) where id='3cf0c766-858f-5a18-a62a-cb259efe0ddd' and round(json_extract(content,'$.data."Multi Chorus".children.Rate.value'),2)=0.6;
insert into blocks(id,type,name,content,is_readonly) select '7c1e0b52-5a0c-4f53-9b1e-13700c1ea501','MULTI CHORUS','Clean Sub','{"data":{"Multi Chorus":{"childorder":["Sync","Rate","Depth","Mix","Width","PreDelay","Voices","LoCut","LFOShape"],"children":{"LFOShape":{"string":"Tri","type":4},"Mix":{"type":0,"value":80},"Depth":{"type":0,"value":70},"PreDelay":{"type":0,"value":0},"LoCut":{"type":0,"value":461},"Width":{"type":0,"value":0},"Voices":{"string":"4","type":4},"Rate":{"type":0,"value":1.17},"Sync":{"state":false,"type":1}}}},"info":{"version":"1.0.9"}}',0 where not exists (select 1 from blocks where type='MULTI CHORUS' and name='Clean Sub');
insert or ignore into settings(id,name,value) values('5c0a1370-50b0-4e51-9a11-5a7c2e000137','mx5_starcz_suboct_v137','1');
commit;
