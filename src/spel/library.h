// Functions of Microsoft's library that tools/inventory.py could not name, for the comparison.
// ??_E and ??_G are both names of a deleting destructor. The comparison knows one of the two for an address;
// here stands the one that it finds.

// LIBRARY: SPEL 0x004c8b9f
// _atoi

// LIBRARY: SPEL 0x004c7933
// _srand

// LIBRARY: SPEL 0x004c98ec
// _malloc

// The compiler makes this one. It calls the constructor of each item of an array.
// SYNTHETIC: SPEL 0x00405930
// ??_H@YGXPAXIHP6EX0@Z@Z

// The table of start-up functions, from __cinit (0x004c964c). The comparison needs its borders to
// pair the functions that set up the globals of each source file.
// GLOBAL: SPEL 0x004f0000
// ___xc_a

// GLOBAL: SPEL 0x004f06f8
// ___xc_z

// What the start-up functions of <iostream> call.
// LIBRARY: SPEL 0x004ba74f
// ??1Init@ios_base@std@@QAE@XZ

// LIBRARY: SPEL 0x004bac7f
// ??1_Winit@std@@QAE@XZ

// std::string. Template code of <string>, compiled into the objects of the game.
// LIBRARY: SPEL 0x00405bf0
// ?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z

// LIBRARY: SPEL 0x00405d20
// ?_Copy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z

// std::operator+(const std::string&, const char*)
// LIBRARY: SPEL 0x0045c6f0
// ??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@PBD@Z

// LIBRARY: SPEL 0x0045c560
// ?substr@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBE?AV12@II@Z

// std::operator+(const std::string&, const std::string&)
// LIBRARY: SPEL 0x0045f000
// ??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@0@Z

// LIBRARY: SPEL 0x00405b80
// ?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z

// std::string::assign(const char*, size_type)
// LIBRARY: SPEL 0x00415b20
// ?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z

// std::string::assign(const std::string&, size_type, size_type)
// LIBRARY: SPEL 0x00405980
// ?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z

// std::string::find(const char*, size_type, size_type)
// LIBRARY: SPEL 0x00412c40
// ?find@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIPBDII@Z

// std::string::string(const allocator&)
// LIBRARY: SPEL 0x004b3470
// ??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV?$allocator@D@1@@Z

// GLOBAL: SPEL 0x004e02e0
// std::basic_string<char,std::char_traits<char>,std::allocator<char> >::npos

// LIBRARY: SPEL 0x00405e30
// ?_Split@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ

// LIBRARY: SPEL 0x00405bd0
// ?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z

// The empty text that _Nullstr returns.
// GLOBAL: SPEL 0x004e02dc
// ?_C@?1??_Nullstr@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@CAPBDXZ@4DB

// LIBRARY: SPEL 0x004bb91d
// ?_Xran@std@@YAXXZ

// LIBRARY: SPEL 0x004c7f00
// _memmove

// What that code calls.
// LIBRARY: SPEL 0x004bb82a
// ??3@YAXPAX@Z

// LIBRARY: SPEL 0x004c8235
// ??2@YAPAXI@Z

// LIBRARY: SPEL 0x004bb835
// ?_Xlen@std@@YAXXZ

// LIBRARY: SPEL 0x0040dce0
// ?erase@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@II@Z

// LIBRARY: SPEL 0x0045c820
// ??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@PBDABV10@@Z

// LIBRARY: SPEL 0x004607d0
// ?compare@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEHABV12@@Z

// LIBRARY: SPEL 0x00466270
// ?compare@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEHPBD@Z

// LIBRARY: SPEL 0x004662d0
// ?compare@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEHIIPBDI@Z

// LIBRARY: SPEL 0x00460f30
// ?append@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ID@Z

// LIBRARY: SPEL 0x00466190
// ?append@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z

// LIBRARY: SPEL 0x00405d10
// ?max_size@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIXZ

// LIBRARY: SPEL 0x00412b20
// ??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV01@@Z

// LIBRARY: SPEL 0x00458f50
// ?_Freeze@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ

// LIBRARY: SPEL 0x0049d810
// ??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBDABV?$allocator@D@1@@Z

// LIBRARY: SPEL 0x004bdfbc
// ?uncaught_exception@std@@YA_NXZ

// LIBRARY: SPEL 0x004c8fa0
// __chkstk

// LIBRARY: SPEL 0x004c9d86
// _fgetc

// LIBRARY: SPEL 0x004ca21f
// _localeconv

// Every file that includes <string> has a start-up function that sets up std::ctype<wchar_t>::id,
// and this byte tells whether an earlier one did it already.
// GLOBAL: SPEL 0x0059bdb4
// ??_B?1???id@?$ctype@G@std@@$D@@9@51

// GLOBAL: SPEL 0x0059b4e0
// std::cout

// The exceptions of <stdexcept>. The code comes from the objects of the game, like that of <string>.
// LIBRARY: SPEL 0x0049d020
// ??0logic_error@std@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@@Z

// LIBRARY: SPEL 0x0049d190
// ?what@logic_error@std@@UBEPBDXZ

// LIBRARY: SPEL 0x0049d1a0
// ?_Doraise@logic_error@std@@MBEXXZ

// LIBRARY: SPEL 0x0049d1c0
// ??0logic_error@std@@QAE@ABV01@@Z

// LIBRARY: SPEL 0x0049d320
// ??1logic_error@std@@UAE@XZ

// LIBRARY: SPEL 0x0049d370
// ?_Doraise@out_of_range@std@@MBEXXZ

// LIBRARY: SPEL 0x0049d390
// ??_Elogic_error@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x0049d3b0
// ??0out_of_range@std@@QAE@ABV01@@Z

// LIBRARY: SPEL 0x004a5c80
// ??0out_of_range@std@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@@Z

// VTABLE: SPEL 0x004e17a4
// class std::logic_error

// VTABLE: SPEL 0x004e17b4
// class std::out_of_range

// VTABLE: SPEL 0x004e186c
// class std::locale::facet

// GLOBAL: SPEL 0x004e94d0
// _TI3?AVout_of_range@std@@

// GLOBAL: SPEL 0x004e9540
// _TI2?AVlogic_error@std@@

// The numbers of open files, for dxdraw/fileio.cpp.
// LIBRARY: SPEL 0x004d7cf7
// _fileno

// LIBRARY: SPEL 0x004d7c7f
// _filelength

// LIBRARY: SPEL 0x00405960
// ??_F?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXXZ

// LIBRARY: SPEL 0x004b8060
// ??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ

// DirectSound, for dxdraw/sound.cpp. The dsound.lib of the compiler imports the functions by number, so their names
// are not in our build.
// LIBRARY: SPEL 0x004ba478
// _DirectSoundEnumerateA@8

// LIBRARY: SPEL 0x004ba47e
// _DirectSoundCreate@12

// GLOBAL: SPEL 0x004e1588
// IID_IDirectSound3DBuffer


// The streams of <istream>, <ostream>, <fstream> and <locale>, in the same way.
// LIBRARY: SPEL 0x0049db50
// ??1locale@std@@QAE@XZ

// LIBRARY: SPEL 0x0049db70
// ?_Decref@facet@locale@std@@QAEPAV123@XZ

// LIBRARY: SPEL 0x0049db90
// ??_D?$basic_ifstream@DU?$char_traits@D@std@@@std@@QAEXXZ

// LIBRARY: SPEL 0x0049dd30
// ??1?$basic_ios@DU?$char_traits@D@std@@@std@@UAE@XZ

// LIBRARY: SPEL 0x0049dd40
// ?setstate@?$basic_ios@DU?$char_traits@D@std@@@std@@QAEXH_N@Z

// LIBRARY: SPEL 0x0049dd70
// ??1?$basic_istream@DU?$char_traits@D@std@@@std@@UAE@XZ

// LIBRARY: SPEL 0x0049dd80
// ??1?$basic_streambuf@DU?$char_traits@D@std@@@std@@UAE@XZ

// LIBRARY: SPEL 0x0049ddc0
// ?pbackfail@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MAEHH@Z

// LIBRARY: SPEL 0x0049ddd0
// ?underflow@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MAEHXZ

// LIBRARY: SPEL 0x0049dde0
// ?uflow@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MAEHXZ

// LIBRARY: SPEL 0x0049de10
// ?xsgetn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MAEHPADH@Z

// LIBRARY: SPEL 0x0049deb0
// ??0ios_base@std@@IAE@XZ

// LIBRARY: SPEL 0x0049dec0
// ?xsputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MAEHPBDH@Z

// LIBRARY: SPEL 0x0049df60
// ?seekoff@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MAE?AV?$fpos@H@2@JW4seekdir@ios_base@2@H@Z

// LIBRARY: SPEL 0x0049dfb0
// ??_Eios_base@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x0049dfd0
// ?seekpos@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MAE?AV?$fpos@H@2@V32@H@Z

// LIBRARY: SPEL 0x0049e020
// ?setbuf@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MAEPAV12@PADH@Z

// LIBRARY: SPEL 0x0049e030
// ?sync@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MAEHXZ

// LIBRARY: SPEL 0x0049e040
// ?imbue@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MAEXABVlocale@2@@Z

// LIBRARY: SPEL 0x0049e050
// ??1?$basic_ifstream@DU?$char_traits@D@std@@@std@@UAE@XZ

// LIBRARY: SPEL 0x0049e150
// ??1?$basic_filebuf@DU?$char_traits@D@std@@@std@@UAE@XZ

// LIBRARY: SPEL 0x0049e270
// ?overflow@?$basic_filebuf@DU?$char_traits@D@std@@@std@@MAEHH@Z

// LIBRARY: SPEL 0x0049e450
// ?pbackfail@?$basic_filebuf@DU?$char_traits@D@std@@@std@@MAEHH@Z

// LIBRARY: SPEL 0x0049e5f0
// ?underflow@?$basic_filebuf@DU?$char_traits@D@std@@@std@@MAEHXZ

// LIBRARY: SPEL 0x0049e620
// ?uflow@?$basic_filebuf@DU?$char_traits@D@std@@@std@@MAEHXZ

// LIBRARY: SPEL 0x0049e810
// ?seekoff@?$basic_filebuf@DU?$char_traits@D@std@@@std@@MAE?AV?$fpos@H@2@JW4seekdir@ios_base@2@H@Z

// LIBRARY: SPEL 0x0049e8c0
// ?seekpos@?$basic_filebuf@DU?$char_traits@D@std@@@std@@MAE?AV?$fpos@H@2@V32@H@Z

// LIBRARY: SPEL 0x0049ea70
// ?setbuf@?$basic_filebuf@DU?$char_traits@D@std@@@std@@MAEPAV?$basic_streambuf@DU?$char_traits@D@std@@@2@PADH@Z

// LIBRARY: SPEL 0x0049eaa0
// ?sync@?$basic_filebuf@DU?$char_traits@D@std@@@std@@MAEHXZ

// LIBRARY: SPEL 0x0049eac0
// ??_G?$basic_ios@DU?$char_traits@D@std@@@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x0049eae0
// ??_E?$basic_istream@DU?$char_traits@D@std@@@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x0049eb10
// ??_E?$basic_streambuf@DU?$char_traits@D@std@@@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x0049eb30
// ??_E?$basic_ifstream@DU?$char_traits@D@std@@@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x0049eb60
// ??_G?$basic_filebuf@DU?$char_traits@D@std@@@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x0049eb80
// ?init@?$basic_ios@DU?$char_traits@D@std@@@std@@IAEXPAV?$basic_streambuf@DU?$char_traits@D@std@@@2@_N@Z

// LIBRARY: SPEL 0x0049ebd0
// ?_Init@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IAEXXZ

// LIBRARY: SPEL 0x0049ec30
// ??0?$basic_filebuf@DU?$char_traits@D@std@@@std@@QAE@PAU_iobuf@@@Z

// LIBRARY: SPEL 0x0049edc0
// ?open@?$basic_filebuf@DU?$char_traits@D@std@@@std@@QAEPAV12@PBDH@Z

// LIBRARY: SPEL 0x0049ee90
// ?close@?$basic_filebuf@DU?$char_traits@D@std@@@std@@QAEPAV12@XZ

// LIBRARY: SPEL 0x0049ef30
// ?setg@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IAEXPAD00@Z

// LIBRARY: SPEL 0x0049ef50
// ?setp@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IAEXPAD0@Z

// LIBRARY: SPEL 0x0049ef70
// ?_Init@?$basic_filebuf@DU?$char_traits@D@std@@@std@@IAEXPAU_iobuf@@W4_Initfl@12@@Z

// LIBRARY: SPEL 0x0049f050
// ??0locale@std@@QAE@XZ

// LIBRARY: SPEL 0x0049f070
// ?_Initcvt@?$basic_filebuf@DU?$char_traits@D@std@@@std@@IAEXXZ

// LIBRARY: SPEL 0x0049f240
// ??0bad_cast@std@@QAE@PBD@Z

// LIBRARY: SPEL 0x0049f260
// ??1bad_cast@std@@UAE@XZ

// LIBRARY: SPEL 0x0049f270
// ?_Doraise@bad_cast@std@@MBEXXZ

// LIBRARY: SPEL 0x0049f290
// ??_Ebad_cast@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x0049f2b0
// ??0bad_cast@std@@QAE@ABV01@@Z

// LIBRARY: SPEL 0x0049f2d0
// ?_Incref@facet@locale@std@@QAEXXZ

// LIBRARY: SPEL 0x0049f2e0
// ??0locale@std@@QAE@ABV01@@Z

// LIBRARY: SPEL 0x0049f300
// ?getloc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QAE?AVlocale@2@XZ

// LIBRARY: SPEL 0x0049f330
// ?_Init@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IAEXPAPAD0PAH001@Z

// LIBRARY: SPEL 0x0049f360
// ?_Addfac@std@@YA?AVlocale@1@V21@PAV?$codecvt@DDH@1@@Z

// LIBRARY: SPEL 0x0049f420
// ??0?$codecvt@DDH@std@@QAE@I@Z

// LIBRARY: SPEL 0x0049f490
// ?do_always_noconv@codecvt_base@std@@MBE_NXZ

// LIBRARY: SPEL 0x0049f4a0
// ?do_encoding@codecvt_base@std@@MBEHXZ

// LIBRARY: SPEL 0x0049f4b0
// ??_Gfacet@locale@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x0049f4d0
// ?do_out@?$codecvt@DDH@std@@MBEHAAHPBD1AAPBDPAD3AAPAD@Z

// LIBRARY: SPEL 0x0049f4f0
// ?do_length@?$codecvt@DDH@std@@MBEHAAHPBD1I@Z

// LIBRARY: SPEL 0x0049f510
// ?_Save@?$_Tidyfac@V?$codecvt@DDH@std@@@std@@SAPAV?$codecvt@DDH@2@PAV32@@Z

// LIBRARY: SPEL 0x0049f540
// ?_Tidy@?$_Tidyfac@V?$codecvt@DDH@std@@@std@@SAXXZ

// LIBRARY: SPEL 0x0049f620
// ??0?$basic_ostream@DU?$char_traits@D@std@@@std@@QAE@ABV01@@Z

// LIBRARY: SPEL 0x0049f6f0
// ??_E?$basic_ostream@DU?$char_traits@D@std@@@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x0049f960
// ?put@?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV12@D@Z

// LIBRARY: SPEL 0x0049fad0
// ??1sentry@?$basic_ostream@DU?$char_traits@D@std@@@std@@QAE@XZ

// LIBRARY: SPEL 0x0049fb40
// ?opfx@?$basic_ostream@DU?$char_traits@D@std@@@std@@QAE_NXZ

// LIBRARY: SPEL 0x0049fbc0
// ??6std@@YAAAV?$basic_ostream@DU?$char_traits@D@std@@@0@AAV10@PBD@Z

// LIBRARY: SPEL 0x004a1ae0
// ??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@H@Z

// LIBRARY: SPEL 0x004a1d00
// ??Bid@locale@std@@QAEIXZ

// LIBRARY: SPEL 0x004a1d20
// ?getloc@ios_base@std@@QBE?AVlocale@2@XZ

// LIBRARY: SPEL 0x004a1d50
// ?get@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEHXZ

// LIBRARY: SPEL 0x004a1e50
// ?peek@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEHXZ

// LIBRARY: SPEL 0x004a1f40
// ?ipfx@?$basic_istream@DU?$char_traits@D@std@@@std@@QAE_N_N@Z

// LIBRARY: SPEL 0x004a21b0
// ??0?$ctype@D@std@@QAE@PBF_NI@Z

// LIBRARY: SPEL 0x004a22b0
// ?_Term@?$ctype@D@std@@KAXXZ

// LIBRARY: SPEL 0x004a22c0
// ?do_tolower@?$ctype@D@std@@MBEDD@Z

// LIBRARY: SPEL 0x004a22e0
// ?do_tolower@?$ctype@D@std@@MBEPBDPADPBD@Z

// LIBRARY: SPEL 0x004a2320
// ?do_toupper@?$ctype@D@std@@MBEDD@Z

// LIBRARY: SPEL 0x004a2340
// ?do_toupper@?$ctype@D@std@@MBEPBDPADPBD@Z

// LIBRARY: SPEL 0x004a2380
// ??_E?$ctype@D@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x004a23a0
// ??1?$ctype@D@std@@UAE@XZ

// LIBRARY: SPEL 0x004a23d0
// ?sgetc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QAEHXZ

// LIBRARY: SPEL 0x004a23f0
// ??0?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@QAE@I@Z

// LIBRARY: SPEL 0x004a2450
// ?do_put@?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@MBE?AV?$ostreambuf_iterator@DU?$char_traits@D@std@@@2@V32@AAVios_base@2@D_N@Z

// LIBRARY: SPEL 0x004a2710
// ?sputc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QAEHD@Z

// LIBRARY: SPEL 0x004a2760
// ?do_put@?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@MBE?AV?$ostreambuf_iterator@DU?$char_traits@D@std@@@2@V32@AAVios_base@2@DJ@Z

// LIBRARY: SPEL 0x004a2810
// ?do_put@?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@MBE?AV?$ostreambuf_iterator@DU?$char_traits@D@std@@@2@V32@AAVios_base@2@DK@Z

// LIBRARY: SPEL 0x004a28c0
// ?do_put@?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@MBE?AV?$ostreambuf_iterator@DU?$char_traits@D@std@@@2@V32@AAVios_base@2@DN@Z

// LIBRARY: SPEL 0x004a29b0
// ?do_put@?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@MBE?AV?$ostreambuf_iterator@DU?$char_traits@D@std@@@2@V32@AAVios_base@2@DO@Z

// LIBRARY: SPEL 0x004a2aa0
// ?do_put@?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@MBE?AV?$ostreambuf_iterator@DU?$char_traits@D@std@@@2@V32@AAVios_base@2@DPBX@Z

// LIBRARY: SPEL 0x004a2c60
// ??_G?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x004a2c80
// ??1ctype_base@std@@UAE@XZ

// LIBRARY: SPEL 0x004a2c90
// ?_Fput@?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@KA?AV?$ostreambuf_iterator@DU?$char_traits@D@std@@@2@V32@AAVios_base@2@DPBDII@Z

// LIBRARY: SPEL 0x004a3080
// ?_Iput@?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@KA?AV?$ostreambuf_iterator@DU?$char_traits@D@std@@@2@V32@AAVios_base@2@DPADI@Z

// LIBRARY: SPEL 0x004a34a0
// ?_Rep@?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@KA?AV?$ostreambuf_iterator@DU?$char_traits@D@std@@@2@V32@DI@Z

// LIBRARY: SPEL 0x004a3520
// ?falsename@?$numpunct@D@std@@QBE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ

// LIBRARY: SPEL 0x004a3540
// ?truename@?$numpunct@D@std@@QBE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ

// LIBRARY: SPEL 0x004a3560
// ??4?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@QAEAAV01@D@Z

// LIBRARY: SPEL 0x004a35c0
// ?grouping@?$numpunct@D@std@@QBE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ

// LIBRARY: SPEL 0x004a35e0
// ??0?$numpunct@D@std@@QAE@I@Z

// LIBRARY: SPEL 0x004a3700
// ?do_decimal_point@?$numpunct@D@std@@MBEDXZ

// LIBRARY: SPEL 0x004a3710
// ?do_thousands_sep@?$numpunct@D@std@@MBEDXZ

// LIBRARY: SPEL 0x004a3720
// ?do_grouping@?$numpunct@D@std@@MBE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ

// LIBRARY: SPEL 0x004a37f0
// ?do_falsename@?$numpunct@D@std@@MBE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ

// LIBRARY: SPEL 0x004a38c0
// ?do_truename@?$numpunct@D@std@@MBE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ

// LIBRARY: SPEL 0x004a3990
// ??_E?$numpunct@D@std@@UAEPAXI@Z

// LIBRARY: SPEL 0x004a39b0
// ??1?$numpunct@D@std@@UAE@XZ

// LIBRARY: SPEL 0x004a39e0
// ?_Save@?$_Tidyfac@V?$ctype@D@std@@@std@@SAPAV?$ctype@D@2@PAV32@@Z

// LIBRARY: SPEL 0x004a3a10
// ?_Save@?$_Tidyfac@V?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@@std@@SAPAV?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@2@PAV32@@Z

// LIBRARY: SPEL 0x004a3a40
// ?_Save@?$_Tidyfac@V?$numpunct@D@std@@@std@@SAPAV?$numpunct@D@2@PAV32@@Z

// LIBRARY: SPEL 0x004a3a70
// ?_Tidy@?$_Tidyfac@V?$ctype@D@std@@@std@@SAXXZ

// LIBRARY: SPEL 0x004a3ad0
// ?_Tidy@?$_Tidyfac@V?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@std@@@std@@SAXXZ

// LIBRARY: SPEL 0x004a3b30
// ?_Tidy@?$_Tidyfac@V?$numpunct@D@std@@@std@@SAXXZ

// LIBRARY: SPEL 0x004a45b0
// ?write@?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV12@PBDH@Z

// LIBRARY: SPEL 0x004a4710
// ?flush@?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV12@XZ

// LIBRARY: SPEL 0x004a4770
// ?read@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV12@PADH@Z

// LIBRARY: SPEL 0x004a4de0
// ??_Dostrstream@std@@QAEXXZ

// LIBRARY: SPEL 0x004aa350
// ??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@N@Z

// LIBRARY: SPEL 0x004aa580
// ??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@PBX@Z

// LIBRARY: SPEL 0x004bdf82
// __Getcvt

// LIBRARY: SPEL 0x004be8de
// ?setiosflags@std@@YA?AU?$_Smanip@H@1@H@Z

// LIBRARY: SPEL 0x004be8bd
// ?resetiosflags@std@@YA?AU?$_Smanip@H@1@H@Z

// LIBRARY: SPEL 0x004be90b
// ?setw@std@@YA?AU?$_Smanip@H@1@H@Z

// VTABLE: SPEL 0x004e1184
// class std::basic_ifstream<char, struct std::char_traits<char>>

// GLOBAL: SPEL 0x004e1188
// std::basic_ifstream<char, struct std::char_traits<char>>::`vbtable'

// GLOBAL: SPEL 0x004e1190
// std::basic_ostream<char, struct std::char_traits<char>>::`vbtable'

// VTABLE: SPEL 0x004e1664
// class std::basic_ostream<char, struct std::char_traits<char>>

// VTABLE: SPEL 0x004e165c
// class std::basic_istream<char, struct std::char_traits<char>>

// VTABLE: SPEL 0x004e166c
// class std::basic_ios<char, struct std::char_traits<char>>

// VTABLE: SPEL 0x004e167c
// class std::basic_filebuf<char, struct std::char_traits<char>>

// VTABLE: SPEL 0x004e16b4
// class std::basic_streambuf<char, struct std::char_traits<char>>

// GLOBAL: SPEL 0x004e17d8
// std::_Fpz

// VTABLE: SPEL 0x004e1838
// class std::ios_base

// VTABLE: SPEL 0x004e18cc
// class std::codecvt<char, char, int>

// VTABLE: SPEL 0x004e1908
// class std::num_put<char, class std::ostreambuf_iterator<char, struct std::char_traits<char>>>

// VTABLE: SPEL 0x004e18ec
// class std::numpunct<char>

// VTABLE: SPEL 0x004e1954
// class std::ctype<char>

// VTABLE: SPEL 0x004e1984
// class std::bad_cast

// GLOBAL: SPEL 0x004e9618
// _TI1?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@

// GLOBAL: SPEL 0x004e9788
// _TI2?AVbad_cast@std@@

// GLOBAL: SPEL 0x0059b3a0
// ?_Psave@?1??use_facet@std@@YAABV?$codecvt@DDH@2@ABVlocale@2@PBV32@_N@Z@4PBVfacet@42@B

// GLOBAL: SPEL 0x0059b3a4
// std::_Tidyfac<std::codecvt<char,char,int> >::_Facsav

// GLOBAL: SPEL 0x0059b3e0
// ?_Psave@?1??use_facet@std@@YAABV?$num_put@DV?$ostreambuf_iterator@DU?$char_traits@D@std@@@std@@@2@ABVlocale@2@PBV32@_N@Z@4PBVfacet@42@B

// GLOBAL: SPEL 0x0059b3e4
// ?_Psave@?1??use_facet@std@@YAABV?$ctype@D@2@ABVlocale@2@PBV32@_N@Z@4PBVfacet@42@B

// GLOBAL: SPEL 0x0059b3e8
// ?_Psave@?1??use_facet@std@@YAABV?$numpunct@D@2@ABVlocale@2@PBV32@_N@Z@4PBVfacet@42@B

// GLOBAL: SPEL 0x0059b3ec
// std::_Tidyfac<std::ctype<char> >::_Facsav

// GLOBAL: SPEL 0x0059b3f0
// std::_Tidyfac<std::num_put<char,std::ostreambuf_iterator<char,std::char_traits<char> > > >::_Facsav

// GLOBAL: SPEL 0x0059b3f4
// std::_Tidyfac<std::numpunct<char> >::_Facsav

// GLOBAL: SPEL 0x0059b870
// std::locale::_Locimp::_Global

// GLOBAL: SPEL 0x0059b874
// std::locale::id::_Id_cnt

// GLOBAL: SPEL 0x0059b878
// std::ctype<char>::_Cltab

// GLOBAL: SPEL 0x0059b87c
// std::codecvt<char,char,int>::id

// GLOBAL: SPEL 0x0059b884
// std::ctype<char>::id

// GLOBAL: SPEL 0x0059b888
// std::numpunct<char>::id

// GLOBAL: SPEL 0x0059b88c
// std::num_put<char,std::ostreambuf_iterator<char,std::char_traits<char> > >::id

// GLOBAL: SPEL 0x0059bdb8
// ?_Stinit@?1??_Init@?$basic_filebuf@DU?$char_traits@D@std@@@std@@IAEXPAU_iobuf@@W4_Initfl@23@@Z@4HA

// GLOBAL: SPEL 0x0059bdbc
// std::fpos<int>::_Stz

// What the input library uses: throwing strings, vectors and DirectInput.
// LIBRARY: SPEL 0x004aac10
// ?_Destroy@?$vector@VInputCommandRef@@V?$allocator@VInputCommandRef@@@std@@@std@@IAEXPAVInputCommandRef@@0@Z

// LIBRARY: SPEL 0x004ba108
// _DirectInputCreateA@16

// GLOBAL: SPEL 0x004ba460
// c_dfDIJoystick

// GLOBAL: SPEL 0x004ba0f0
// c_dfDIKeyboard

// GLOBAL: SPEL 0x004ba180
// c_dfDIMouse

// GLOBAL: SPEL 0x004e15b8
// IID_IDirectInputDevice2A

// The interfaces and the kinds of drivers of Direct3D.
// GLOBAL: SPEL 0x004e1518
// IID_IDirect3DTexture2

// GLOBAL: SPEL 0x004e1528
// IID_IDirect3DRampDevice

// GLOBAL: SPEL 0x004e1538
// IID_IDirect3DRGBDevice

// GLOBAL: SPEL 0x004e1548
// IID_IDirect3DHALDevice

// GLOBAL: SPEL 0x004e1558
// IID_IDirect3D2

// The interfaces of DirectDraw.
// GLOBAL: SPEL 0x004e1568
// IID_IDirectDrawSurface2

// GLOBAL: SPEL 0x004e1578
// IID_IDirectDraw2
