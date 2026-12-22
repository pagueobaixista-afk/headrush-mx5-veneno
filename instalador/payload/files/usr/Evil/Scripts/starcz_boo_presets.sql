-- MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Ver AVISO_IA.md.
-- Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva. Ver AVISO_IA.md.
-- Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively.
-- [v11.10 Claude 20/12/2026] Presets do Starcz Boo Booster (banco do Antigravity) convertidos para o mapa novo (BASS e TREBLE flat em 50%).
-- Tira os 6 de fabrica do White Boost, acerta o +DEFAULT e poe BOO 01..08. Uma vez so; nao mexe em rig.
begin immediate;
delete from blocks where type='WHITE BOOST' and upper(name) in ('ANALOG WARMTH','BAD BREATH - BASS','BRIGHT CUT','CRUNCH','DIRT','FULL GAIN');
update blocks set content='{"data":{"White Boost":{"childorder":["Gain","Treble","Bass","Volume"],"children":{"Bass":{"type":0,"value":50},"Gain":{"type":0,"value":22},"Treble":{"type":0,"value":50},"Volume":{"type":0,"value":50}}}},"info":{"version":"1.0.9"}}' where type='WHITE BOOST' and name='+DEFAULT';
insert into blocks(id,type,name,content,is_readonly) select v.column1,'WHITE BOOST',v.column2,v.column3,0 from (values
('b0010001-57a2-4c01-9a01-7e57b0000001', 'BOO 01 Clean Solo +6dB', '{"data":{"White Boost":{"childorder":["Gain","Treble","Bass","Volume"],"children":{"Bass":{"type":0,"value":50},"Gain":{"type":0,"value":22},"Treble":{"type":0,"value":50},"Volume":{"type":0,"value":50}}}},"info":{"version":"1.0.9"}}'),
('b0010002-57a2-4c02-9a02-7e57b0000002', 'BOO 02 Clean Tight Gtr', '{"data":{"White Boost":{"childorder":["Gain","Treble","Bass","Volume"],"children":{"Bass":{"type":0,"value":20},"Gain":{"type":0,"value":25},"Treble":{"type":0,"value":59},"Volume":{"type":0,"value":50}}}},"info":{"version":"1.0.9"}}'),
('b0010003-57a2-4c03-9a03-7e57b0000003', 'BOO 03 JFET Always On', '{"data":{"White Boost":{"childorder":["Gain","Treble","Bass","Volume"],"children":{"Bass":{"type":0,"value":55},"Gain":{"type":0,"value":48},"Treble":{"type":0,"value":59},"Volume":{"type":0,"value":32}}}},"info":{"version":"1.0.9"}}'),
('b0010004-57a2-4c04-9a04-7e57b0000004', 'BOO 04 JFET Slap Spark', '{"data":{"White Boost":{"childorder":["Gain","Treble","Bass","Volume"],"children":{"Bass":{"type":0,"value":70},"Gain":{"type":0,"value":58},"Treble":{"type":0,"value":78},"Volume":{"type":0,"value":28}}}},"info":{"version":"1.0.9"}}'),
('b0010005-57a2-4c05-9a05-7e57b0000005', 'BOO 05 Tube DI Studio', '{"data":{"White Boost":{"childorder":["Gain","Treble","Bass","Volume"],"children":{"Bass":{"type":0,"value":67},"Gain":{"type":0,"value":82},"Treble":{"type":0,"value":59},"Volume":{"type":0,"value":25}}}},"info":{"version":"1.0.9"}}'),
('b0010006-57a2-4c06-9a06-7e57b0000006', 'BOO 06 Tube DI Fat 5Str', '{"data":{"White Boost":{"childorder":["Gain","Treble","Bass","Volume"],"children":{"Bass":{"type":0,"value":79},"Gain":{"type":0,"value":88},"Treble":{"type":0,"value":55},"Volume":{"type":0,"value":22}}}},"info":{"version":"1.0.9"}}'),
('b0010007-57a2-4c07-9a07-7e57b0000007', 'BOO 07 Tube DI Vintage', '{"data":{"White Boost":{"childorder":["Gain","Treble","Bass","Volume"],"children":{"Bass":{"type":0,"value":73},"Gain":{"type":0,"value":78},"Treble":{"type":0,"value":20},"Volume":{"type":0,"value":26}}}},"info":{"version":"1.0.9"}}'),
('b0010008-57a2-4c08-9a08-7e57b0000008', 'BOO 08 Tube DI TightStg', '{"data":{"White Boost":{"childorder":["Gain","Treble","Bass","Volume"],"children":{"Bass":{"type":0,"value":24},"Gain":{"type":0,"value":85},"Treble":{"type":0,"value":66},"Volume":{"type":0,"value":26}}}},"info":{"version":"1.0.9"}}')
) v where not exists (select 1 from blocks b where b.id=v.column1 or (b.type='WHITE BOOST' and b.name=v.column2));
insert or ignore into settings(id,name,value) values('5c0a1110-b000-4e51-9a11-5a7c2e000002','mx5_starcz_boo_v1110','1');
commit;
