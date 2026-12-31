cmake_minimum_required (VERSION 3.7.2 FATAL_ERROR)

if (APPLE)
  #
  # The following variables define the portability and compatability attributes of the Mac macOS build
  # they are choosen with care and should not be changed without good cause.
  #
  # Among other things these options are chosen to match the portability and compatability options of the
  # Qt framework dylibs which can be checked as follows:
  #
  # otool -l <binary> | grep -A3 LC_VERSION_MIN_MACOSX
  #
  set (CMAKE_OSX_DEPLOYMENT_TARGET 10.12
    CACHE STRING "Earliest version of macOS supported

Earliest version we can support with Qt 5.12, C++11 & libc++ is 10.13.
Do not override this if you intend to build an official deployable installer.")
  set (CMAKE_OSX_SYSROOT /Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX10.13.sdk
    CACHE STRING "Mac OS X SDK to build with

Change this to the newest SDK available that you can install on your system (>10.14 preferred).
Do not override this if you intend to build an official deployable installer.")
endif (APPLE)

project (jtdx C CXX Fortran)

#
# CMake policies
#
if (POLICY CMP0020)
  cmake_policy (SET CMP0020 NEW) # link to Qt winmain on Windows
endif (POLICY CMP0020)

if (POLICY CMP0043)
  cmake_policy (SET CMP0043 NEW) # ignore COMPILE_DEFINITIONS_<CONFIG>
endif (POLICY CMP0043)

if (POLICY CMP0063)
  cmake_policy (SET CMP0063 NEW) # honour visibility properties for all library types
endif (POLICY CMP0063)

if (POLICY CMP0071)
  cmake_policy (SET CMP0071 NEW) # run automoc and autouic on generated sources
endif (POLICY CMP0071)

include (${PROJECT_SOURCE_DIR}/CMake/VersionCompute.cmake)
message (STATUS "Building ${CMAKE_PROJECT_NAME}-${wsjtx_VERSION}")

#
# project information
#
# CE3TSK: the packaged product's identity - who built THIS, not who built what it grew from.
# These strings are what an operator sees in the Windows installer, in the exe's Properties ->
# Details pane (CompanyName, LegalCopyright, ProductName) and in the Debian package's
# maintainer and copyright fields. They all still named UA3DJY and ES1JA, with contact
# addresses that reach neither of them about this fork.
#
# The lineage is NOT dropped, it is stated: the copyright line names the fork first and then
# the work it derives from, which is what the GPL asks for, and the About dialog carries the
# full JTDX and WSJT-X attribution with every contributor. The WIN32 branch stays ASCII
# because NSIS VersionInfo and the Windows resource are happier without diacritics.
#
# PROJECT_CONTACT must be a real RFC822 address: it becomes the Debian package's Maintainer
# field and the changelog trailer, where a bare URL is rejected by lintian as malformed - and
# the name carries no comma there for the same reason, which is also the ham convention this
# project writes new text in ("Name CALLSIGN"). The inherited JTDX and WSJT-X names inside the
# copyright line keep their own punctuation.
#
# THE ADDRESS IS jtdx_contest@ce3tsk.com, the project's own mailbox, and it is the only address
# that belongs in anything published - packages, the web site, artwork. The operator's personal
# address is not to appear in shipped artifacts.
set (PROJECT_NAME "JTDX_contest")
if (WIN32)
  set (PROJECT_VENDOR "Tihomir Sokcevic CE3TSK")
  set (PROJECT_CONTACT "Tihomir Sokcevic CE3TSK <jtdx_contest@ce3tsk.com>")
  set (PROJECT_COPYRIGHT "Copyright (C) 2025-2026 Tihomir Sokcevic CE3TSK - derivative work of JTDX (C) 2016-2022 Igor Chernikov, UA3DJY and Arvo Jarve, ES1JA, and WSJT-X (C) 2001-2022 Joe Taylor, K1JT and others - GPLv3")
else ()
  set (PROJECT_VENDOR "Tihomir Sokcevic CE3TSK")
  set (PROJECT_CONTACT "Tihomir Sokcevic CE3TSK <jtdx_contest@ce3tsk.com>")
  set (PROJECT_COPYRIGHT "Copyright (C) 2025-2026 Tihomir Sokcevic CE3TSK - derivative work of JTDX (C) 2016-2022 Igor Chernikov, UA3DJY and Arvo Järve, ES1JA, and WSJT-X (C) 2001-2022 Joe Taylor, K1JT and others - GPLv3")
endif (WIN32)
# CE3TSK: the fork's own home page. It was JTDX's SourceForge project page, which is where
# the Debian package's Homepage field, debian/copyright and the Windows installer's "Web Site"
# link and About URL all pointed - none of them anything to do with this fork. PROJECT_MANUAL
# and PROJECT_MANUAL_DIRECTORY_URL are gone with it: they named an old SourceForge wiki path
# (index.php/videos-guides) for a manual this fork does not ship, and their only reader in the
# program was a commented-out menu action.
set (PROJECT_HOMEPAGE https://ce3tsk.com/)
set (PROJECT_SAMPLES_UPLOAD_DEST frs.sourceforge.net:/home/frs/project/wsjt/)
set (PROJECT_SUMMARY_DESCRIPTION "${PROJECT_NAME} - Digital Modes for Amateur Radio.")
set (PROJECT_DESCRIPTION "JTDX_contest: Digital Modes for Weak Signal Communications in Amateur Radio, with a rebuilt FT8/FT4 decoder and WW Digi DX Contest support")
#set (CMAKE_PROJECT_DESCRIPTION ${PROJECT_DESCRIPTION})

set (CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/CMake/Modules ${CMAKE_MODULE_PATH})

# make sure that the default configuration is a RELEASE
if (NOT CMAKE_BUILD_TYPE)
  set (CMAKE_BUILD_TYPE RELEASE CACHE STRING
    "Choose the type of build, options are: None Debug Release."
    FORCE)
endif (NOT CMAKE_BUILD_TYPE)
if (CMAKE_BUILD_TYPE MATCHES "[Dd][Ee][Bb][Uu][Gg]")
  set (is_debug_build 1)
endif ()


#
# Options & features
#
#	Some of these directly effect compilation by being defined in
#	wsjtx_config.h.in which makes them available to the C/C++
#	pre-processor.
#
include (CMakeDependentOption)

# Allow the developer to select if Dynamic or Static libraries are built
OPTION (BUILD_SHARED_LIBS "Build Shared Libraries" OFF)
# Set the LIB_TYPE variable to STATIC
SET (LIB_TYPE STATIC)
if (BUILD_SHARED_LIBS)
  # User wants to build Dynamic Libraries, so change the LIB_TYPE variable to CMake keyword 'SHARED'
  set (LIB_TYPE SHARED)
endif (BUILD_SHARED_LIBS)

option (UPDATE_TRANSLATIONS "Update source translation translations/*.ts
files (WARNING: make clean will delete the source .ts files! Danger!)")
option (WSJT_SHARED_RUNTIME "Debugging option that allows running from a shared Cloud directory.")
option (WSJT_QDEBUG_TO_FILE "Redirect Qt debuging messages to a trace file.")
option (WSJT_TRACE_CAT "Debugging option that turns on CAT diagnostics.")
option (WSJT_TRACE_CAT_POLLS "Debugging option that turns on CAT diagnostics during polling.")
option (WSJT_HAMLIB_TRACE "Debugging option that turns on minimal Hamlib internal diagnostics.")
option (WSJT_SOFT_KEYING "Apply a ramp to CW keying envelope to reduce transients." ON)
option (WSJT_SKIP_MANPAGES "Skip *nix manpage generation.")
option (WSJT_GENERATE_DOCS "Generate documentation files." ON)
option (WSJT_RIG_NONE_CAN_SPLIT "Allow split operation with \"None\" as rig.")
option (WSJT_TRACE_UDP "Debugging option that turns on UDP message protocol diagnostics.")
option (WSJT_BUILD_UTILS "Build simulators and code demonstrators." ON)
option (JTDX_DEBUG_TO_FILE "Write debu to jtdx_debug.txt.")
# CE3TSK 2026-12-26 (TODO.md 3.-324): gfortran's array bounds checks in a release build are a build option, off unless
# asked for. Stock JTDX compiled every release build's Fortran with -fbounds-check; the checks cost run time in every
# decoder (WSJT-X took them out of its release build in v3.2.0-rc1 for that), and most where a loop walks arrays - the
# Q65 search with a DX call across the whole passband. ON is for the build the decoder's tests run on
# (cmake -DJTDX_FORTRAN_BOUNDS_CHECK=ON): there an index outside an array stops the decoder with a line that names
# the array, where a build without the checks reads or writes past it in silence. A debug build has the checks
# whatever this says.
option (JTDX_FORTRAN_BOUNDS_CHECK "Compile a release build's Fortran with array bounds checks (the decoder tests' build; costs run time).")

CMAKE_DEPENDENT_OPTION (WSJT_HAMLIB_VERBOSE_TRACE "Debugging option that turns on full Hamlib internal diagnostics." OFF WSJT_HAMLIB_TRACE OFF)
CMAKE_DEPENDENT_OPTION (WSJT_QDEBUG_IN_RELEASE "Leave Qt debugging statements in Release configuration." OFF
  "NOT is_debug_build" OFF)
CMAKE_DEPENDENT_OPTION (WSJT_ENABLE_EXPERIMENTAL_FEATURES "Enable features not fully ready for public releases." ON
  is_debug_build OFF)
CMAKE_DEPENDENT_OPTION (WSJT_CREATE_WINMAIN
  "The wsjtx target is normally built as GUI executable with a WinMain entry point on Windows,
if you want a console application instead then set this option to OFF.

If you just want to see the debug output from the application then the easiest way is to
attach a debugger which will then receive the console output inside its console." ON
  "WIN32" OFF)

set (PROJECT_ARCHITECTURE "${CMAKE_SYSTEM_PROCESSOR}")
if (NOT PROJECT_ARCHITECTURE)
  # This is supposed to happen already on Windows
  if (CMAKE_SIZEOF_VOID_P MATCHES 8)
    set (PROJECT_ARCHITECTURE "x64")
  else ()
    set (PROJECT_ARCHITECTURE "$ENV{PROCESSOR_ARCHITECTURE}")
  endif ()
endif (NOT PROJECT_ARCHITECTURE)
message (STATUS "******************************************************")
message (STATUS "Building for for: ${CMAKE_SYSTEM_NAME}-${PROJECT_ARCHITECTURE}")
message (STATUS "******************************************************")


#
# install locations
#

if (APPLE)
  # CE3TSK: the bundle is JTDX_contest.app, not jtdx.app - the same collision fix as the
  # jtdx_contest.desktop rename on Linux and the JTDX_contest shortcut on Windows: a stock JTDX
  # install owns /Applications/jtdx.app and the two would overwrite each other.
  # WSJTX_BUNDLE_NAME was already referenced by Darwin/postflight.sh.in and CPACK_BUNDLE_NAME but
  # was never SET anywhere, so both expanded to empty; defining it here fixes that too.
  set (WSJTX_BUNDLE_NAME JTDX_contest)
  set (CMAKE_INSTALL_BINDIR ${WSJTX_BUNDLE_NAME}.app/Contents/MacOS)
  set (CMAKE_INSTALL_DATAROOTDIR ${WSJTX_BUNDLE_NAME}.app/Contents/Resources)
endif ()

include (GNUInstallDirs)

set (PLUGIN_DESTINATION ${CMAKE_INSTALL_LIBDIR}/plugins)
set (QT_CONF_DESTINATION ${CMAKE_INSTALL_BINDIR})
if (WIN32)
  set (PLUGIN_DESTINATION plugins)
elseif (APPLE)
  set (PLUGIN_DESTINATION ${CMAKE_INSTALL_BINDIR}/../PlugIns)
  set (QT_CONF_DESTINATION ${CMAKE_INSTALL_DATAROOTDIR})
endif ()

set (WSJT_PLUGIN_DESTINATION ${PLUGIN_DESTINATION} CACHE PATH "Path for plugins")
set (WSJT_QT_CONF_DESTINATION ${QT_CONF_DESTINATION} CACHE PATH "Path for the qt.conf file")


#
# Project sources
#
set (wsjt_qt_CXXSRCS
  qt_helpers.cpp
  MetaDataRegistry.cpp
  NetworkServerLookup.cpp
  revision_utils.cpp
  WFPalette.cpp
  Radio.cpp
  NonInheritingProcess.cpp
  IARURegions.cpp
  Bands.cpp
  Modes.cpp
  FrequencyList.cpp
  StationList.cpp
  FrequencyLineEdit.cpp
  FrequencyDeltaLineEdit.cpp
  CandidateKeyFilter.cpp
  ForeignKeyDelegate.cpp
  LiveFrequencyValidator.cpp
  GetUserId.cpp
  TraceFile.cpp
  AudioDevice.cpp
  Transceiver.cpp
  TransceiverBase.cpp
  EmulateSplitTransceiver.cpp
  TransceiverFactory.cpp
  PollingTransceiver.cpp
  HamlibTransceiver.cpp
  TCITransceiver.cpp
  HRDTransceiver.cpp
  DXLabSuiteCommanderTransceiver.cpp
  NetworkMessage.cpp
  MessageClient.cpp
  LettersSpinBox.cpp
  HelpTextWindow.cpp
# CE3TSK 2026-09-25: DisplayManual.cpp is gone - JTDX's online-manual finder. Its last user
# was F1, which now opens the site directly; the finder's give-up path built a URL out of an
# empty manual name and sent Windows users to a 404 (TODO.md 3.-1).
  FrequencyDelegate.cpp
  FrequencyDeltaDelegate.cpp
  )

set (wsjt_qtmm_CXXSRCS
  Audio/BWFFile.cpp
  )

set (jt9_CXXSRCS
  lib/ipcomm.cpp
  )

set (wsjtx_CXXSRCS
  logbook/adif.cpp
  logbook/countrydat.cpp
  logbook/logbook.cpp
  logbook/licensestates.cpp   # CE3TSK 2026-10-03
  # CE3TSK: the geography tables compiled into the program - which grid squares a DXCC entity
  # occupies, and which US state(s) a square covers.  The two *_data.cpp are GENERATED from
  # geodata/*.json by geodata/make_geodata_headers.py; geodata/geodata_selftest.cpp and
  # geodata_dump.cpp are standalone test programs and deliberately NOT built here.
  geodata/geodata.cpp
  geodata/dxcc_grids_data.cpp
  geodata/grid_states_data.cpp
  qsohistory.cpp
  psk_reporter.cpp
  Modulator.cpp
  jttytxstream.cpp
  Detector.cpp
  logqso.cpp
  exportcabrillo.cpp
  displaytext.cpp
  decodedtext.cpp
  msk144decoder.cpp
  getfile.cpp
  soundout.cpp
  soundin.cpp
  meterwidget.cpp
  signalmeter.cpp
  plotter.cpp
  widegraph.cpp
  fastplot.cpp     # CE3TSK 2026-11-17 (MSK144_PLAN.md step 1b): WSJT-X's Fast Graph, the plot
  fastgraph.cpp    # and the window
  about.cpp
  WsprTxScheduler.cpp
  mainwindow.cpp
  altlayout.cpp   # CE3TSK 2026-10-20: View > Alternative layout
  worldmapview.cpp   # CE3TSK 2026-11-16 (TODO.md 3.-260): View > Reception map, the map
  receptionmap.cpp   # and its window
  q65callerswindow.cpp   # CE3TSK 2026-12-14 (Q65_PLAN.md 8h, P3): View > Q65 Pileup callers
  spotfeed.cpp   # (stage 2) the feed of mqtt.pskreporter.info, listened to
  sequencer_hooks.cpp
  Configuration.cpp
  main.cpp
  eqsl.cpp
  wsprnet.cpp
  WSPRBandHopping.cpp
  JTDXMessageBox.cpp
  JTDXDateTime.cpp
  FileDownload.cpp
  clublog.cpp        # CE3TSK 2026-11-21: Club Log's confirmed QSOs (TODO.md 3.-280)
  qrzlogbook.cpp     # CE3TSK 2026-11-22: QRZ.com's LoTW confirmations (TODO.md 3.-280)
  lotw.cpp           # CE3TSK 2026-11-25: LoTW's own confirmations (TODO.md 3.-299)
  tqsl.cpp           # CE3TSK 2026-11-25: TQSL signs the QSOs sent to LoTW (TODO.md 3.-303)
  qsoupload.cpp      # CE3TSK 2026-11-23: the logged QSOs to Club Log and QRZ.com (TODO.md 3.-282)
  qrzxml.cpp         # CE3TSK 2026-11-24: QRZ.com's XML data, a missing grid's last source (TODO.md 3.-283, stage 3)
  clublogusers.cpp   # CE3TSK 2026-11-24: Club Log's users file, a missing grid's fourth source (TODO.md 3.-283, stage 4)
  logbackup.cpp      # CE3TSK 2026-12-13: backups of the ADIF logs, zipped (TODO.md 3.-388, LOG_BACKUP_PLAN.md)
  obfuscated.cpp     # CE3TSK 2026-11-24: the login files never in clear text - obfuscation, not encryption (TODO.md 3.-288)
  HttpFetch.cpp      # CE3TSK: one in-memory HTTP(S) GET on the same two transports (SUPERFOX_PLAN.md M2)
  FoxVerifier.cpp    # CE3TSK: checks a Fox's one-time code with the verification server
  UpdateChecker.cpp  # CE3TSK: Help > Check for updates, latest.json on ce3tsk.com
  )

set (wsjt_CXXSRCS
  lib/crc10.cpp
  lib/crc12.cpp
  lib/crc14.cpp
  lib/msk144/crc13.cpp
  )
# deal with a GCC v6 UB error message
set_source_files_properties (
  lib/crc10.cpp
  lib/crc12.cpp
  lib/crc14.cpp
  lib/msk144/crc13.cpp
  PROPERTIES COMPILE_FLAGS -fpermissive)

if (WIN32)
  set (wsjt_CXXSRCS
    ${wsjt_CXXSRCS}
    killbyname.cpp
    )

  set (wsjt_qt_CXXSRCS
    ${wsjt_qt_CXXSRCS}
    OmniRigTransceiver.cpp
    )

  # CE3TSK 2026-09-15: FileDownload's Windows transport. Qt 5.15.2 can only do TLS through
  # OpenSSL 1.1, which neither Qt nor Windows ships, so on Windows the fetch goes through
  # WinHTTP and Schannel instead and the installer carries no crypto library at all.
  set (wsjtx_CXXSRCS
    ${wsjtx_CXXSRCS}
    WinHttpFetch.cpp
    )
endif (WIN32)

set (wsjt_FSRCS
  lib/afc10.f90
  lib/afc65b.f90
  lib/afc9.f90
  lib/agcc.f90
  lib/ft4/agccft4.f90
  lib/agccft8.f90
  lib/azdist.f90
  lib/baddata.f90
  lib/baseline.f90
  lib/bpdecode144.f90
  lib/bpdecode174.f90
  lib/ft8v2/bpdecode174_91.f90
  lib/call3list.f90
  lib/ccf2.f90
  lib/ccf65.f90
  lib/chkcall.f90
  lib/chkcrc12a.f90
  lib/ft8v2/chkcrc14a.f90
  lib/chkfalse.f90
  lib/chkfalse8.f90
  lib/chkflscall.f90
  lib/chkftrsd.f90
  lib/chkgrid.f90
  lib/chkprefix.f90
  lib/chkhist.f90
  lib/chklong8.f90
  lib/chkmsg.f90
  lib/chkspecial8.f90
  lib/chkss10.f90
  lib/chkss2.f90
  lib/cqcall3.f90
  lib/crc.f90
  lib/cwfilter.f90
  lib/datacor.f90
  lib/db.f90
  lib/decode9.f90
  lib/decode10.f90
  lib/decode65a.f90
  lib/decode65b.f90
  lib/decoder.f90
  lib/deleted_decodes.f90
  lib/deg2grid.f90
  lib/delbraces.f90
  lib/demod64a.f90
  lib/determ.f90
  lib/downsam10.f90
  lib/downsam9.f90
  lib/downsam9s.f90
  lib/encode174.f90
  lib/ft8v2/encode174_91.f90
  lib/encode232.f90
  lib/entail.f90
  lib/extract.f90
  lib/extract_call.f90
  lib/fano232.f90
  lib/fchisq.f90
  lib/fchisq10.f90
  lib/fchisq65.f90
  lib/fftw3mod.f90
  lib/fil3.f90
  lib/fil3c.f90
  lib/fil4.f90
  lib/filbig.f90
  lib/fillhash.f90
  lib/filt8.f90
  lib/filterscq.f90
  lib/filterscq2.f90
  lib/filtersde.f90
  lib/filtersfree.f90
  lib/filtersstd.f90
  lib/fix_contest_msg.f90
  lib/flat2.f90
  lib/flat4.f90
  lib/fmtmsg.f90
  lib/four2a.f90
  lib/foxgen.f90
  lib/ft4/ft4_baseline.f90
  lib/ft4_decode.f90
  lib/ft4_mod1.f90
  lib/ft4/ft4_downsample.f90
  lib/ft4/ft4sim.f90
  lib/ft2/ft2sim.f90
  lib/ft8_decode.f90
  # CE3TSK 2026-12-01 (Q65_PLAN.md step 0): the Q65 decoder - WSJT-X 3.3.0-beta11's files, in file mode
  # (jtdxjt9 --q65) and, since step 1a, in the running program. test/q65_verbatim.sh holds every line of them that
  # is not WSJT-X's. This program's own: q65_pack77.f90 (what stands between them and this program's packjt77),
  # decode_q65.f90 (the decoder's host), q65_program.f90 (the running program's periods, out of the shared block),
  # q65_files.f90 (file mode). q65sim and q65code are programs of their own, below
  lib/q65/types.f90
  lib/q65/fftw_tsan.f90
  lib/q65/q65_pack77.f90
  lib/q65/q65_apset.f90
  lib/q65/q65_workspace.f90
  lib/q65/q65_codec.f90
  lib/q65/q65_callers.F90
  lib/q65/q65.f90
  lib/q65/q65_decode.f90
  lib/q65/genq65.f90
  lib/q65/q65_ap.f90
  lib/q65/q65_loops.f90
  lib/q65/q65_set_list.f90
  lib/q65/q65_set_list2.f90
  lib/q65/q65_encoding_modules.f90
  lib/q65/spec64.f90
  lib/q65/sec0.f90
  lib/q65/q65_additions.f90
  lib/q65/q65_heard.f90
  lib/q65/q65_side.f90
  lib/q65/q65_subtract.f90
  lib/q65/q65_agc.f90
  lib/q65/q65_avgap.f90
  lib/q65/q65_late.f90
  lib/q65/q65_tone.f90
  lib/q65/q65_open.f90
  lib/q65/q65_near.f90
  lib/q65/q65_others.f90
  lib/q65/q65_fast.f90
  lib/q65/decode_q65.f90
  lib/q65/q65_program.f90
  lib/q65/q65_files.f90
  # CE3TSK 2026-12-14 (Q65_PLAN.md 8h, P3; decision 35): Q65 Pileup's callers - WSJT-X 3.3.0-beta11's list as its window shows
  # it (get_q3list.f90: the callers of the last 24 hours, the Moon's elevation at each one's grid, rm_q3list, jpl_setup), and
  # the Moon routine it asks (moondopjpl.f90, ephem.f90, libration.f90, slasubs.f, and its JPL ephemeris reader jplsubs.f -
  # beta11's, with the status jpl_ephemeris_status.f90 carries; it replaces lib/jplsubs.f, an older copy nothing called)
  lib/q65/jpl_ephemeris_status.f90
  lib/q65/jplsubs.f
  lib/q65/slasubs.f
  lib/q65/libration.f90
  lib/q65/ephem.f90
  lib/q65/moondopjpl.f90
  lib/q65/get_q3list.f90
  # CE3TSK 2026-12-07 (JTTY_PLAN.md step 0): JTTY - WSJT-X 3.3.0-beta11's receiver, its packer of a frame's text and
  # its waveform, as they are: test/jtty_verbatim.sh holds every line of them that is not WSJT-X's. In the library for
  # the four tools below; neither the program nor jtdxjt9 calls any of it before step 1. This program's own:
  # jtty_pack28.f90 (what stands between them and this program's packjt77). packjt77_grammar.f90 is WSJT-X's module
  # of that name - JTTY takes the table of the ARRL sections from it, which is part of what is on the air;
  # waveform_kernels.f90 and ft8_waveform_generator.f90 are the pulse and the wave WSJT-X's JTTY is made with (this
  # program's FT8 keeps its own, lib/gen_ft8wave.f90)
  lib/jtty/jtty_pack28.f90
  lib/jtty/packjt77_grammar.f90
  lib/jtty/waveform_kernels.f90
  lib/jtty/ft8_waveform_generator.f90
  lib/jtty/jtty_tbcc_code_profile.f90
  lib/jtty/tbcc.f90
  lib/jtty/jtty_fec_mod.f90
  lib/jtty/jtty_source_codec.f90
  lib/jtty/jtty_mod.f90
  lib/jtty/jtty_tbcc_list_decoder.f90
  lib/jtty/jtty_tbcc_decoder.f90
  lib/jtty/jtty_frequency_mixer.f90
  lib/jtty/jtty_payload_correlators.f90
  lib/jtty/jttycom.f90
  lib/jtty/jtty_filler.f90
  lib/jtty/jtty_mdecode.f90
  lib/jtty/jtty_receive_context.f90
  lib/jtty/jtty_decode.f90
  lib/jtty/rjtty_sub.f90
  lib/jtty/jtty_peakup.f90
  lib/jtty/jtty_block_pow.f90
  lib/jtty/ana64a.f90
  lib/jtty/genjtty.f90
  lib/jtty/gen_jttywave.f90
  lib/jtty/gen_syncwave.f90
  lib/jtty/subtract_jtty.f90
  # CE3TSK 2026-11-17 (MSK144_PLAN.md step 0): the MSK144 decoder - WSJT-X 3.0.2's routines, in file mode only
  # (jtdxjt9 --msk144). msk144sim and msk144code are programs of their own, below
  lib/msk144/analytic.f90
  lib/msk144/bpdecode128_90.f90
  lib/msk144/bpdecode40.f90
  lib/msk144/chkcrc13a.f90
  lib/msk144/decode_msk144.f90
  lib/msk144/encode_128_90.f90
  lib/msk144/encode_msk40.f90
  lib/msk144/fmtmsg37.f90
  lib/msk144/genmsk_128_90.f90
  lib/msk144/genmsk40.f90
  lib/msk144/makepings.f90
  lib/msk144/msk_spectrum.f90
  lib/msk144/msk_sync_pulses.f90
  lib/msk144/msk144_extra.f90
  lib/msk144/msk144_fast_search.f90
  lib/msk144/msk144_files.f90
  lib/msk144/msk144_freq_search.f90
  lib/msk144/msk144_hash.f90
  lib/msk144/msk144_threads.f90
  lib/msk144/msk144_tries.f90
  lib/msk144/msk144_window.f90
  lib/msk144/hspec.f90
  lib/msk144/msk144decodeframe.f90
  lib/msk144/msk144signalquality.f90
  lib/msk144/msk144spd.f90
  lib/msk144/msk144sync.f90
  lib/msk144/msk40_fast_search.f90
  lib/msk144/msk40_freq_search.f90
  lib/msk144/msk40decodeframe.f90
  lib/msk144/msk40spd.f90
  lib/msk144/msk40sync.f90
  lib/msk144/mskrtd.f90
  lib/msk144/osd128_90.f90
  lib/msk144/tweak1.f90
  lib/msk144/update_msk40_hasharray.f90
  lib/ft8_downsample.f90
  lib/ft8_mod1.f90
  lib/ft8ensemble.f90
  lib/ft8apset.f90
  lib/ft4nn_mod.f90
  lib/ft4b.f90
  lib/thread_ladder.f90
  lib/ft8nn_mod.f90
  lib/ft8b.f90
  lib/ft8mf1.f90
  lib/ft8mfcq.f90
  lib/ft8s.f90
  lib/ft8sd.f90
  lib/ft8sd1.f90
  lib/ft8sim.f90
  lib/ft8sim_gfsk.f90
  lib/fqso_first.f90
  lib/ft4/gen_ft4wave.f90
  lib/gen_ft8wave.f90
  lib/gen_ft8wavesub.f90
  lib/gen10.f90
  lib/gen65.f90
  lib/gen9.f90
  lib/ft4/genft4.f90
  lib/genft8.f90
  lib/genft8sd.f90
  lib/genft8refsig.f90
  lib/genwspr.f90
  lib/geodist.f90
  lib/ft4/get_ft4_bitmetrics.f90
  lib/ft4/getcandidates4.f90
  lib/gfsk_pulse.f90
  lib/graycode.f90
  lib/graycode65.f90
  lib/grayline.f90
  lib/grid2deg.f90
  lib/hash.f90
  lib/hashing.f90
  lib/hintdx73.f90
  lib/hintdx739.f90
  lib/hintdx7310.f90
  lib/hintdxcq.f90
  lib/hintdxgrid.f90
  lib/hintdxgrid9.f90
  lib/hintdxgrid10.f90
  lib/hintdxr.f90
  lib/hintdxr9.f90
  lib/hintdxr10.f90
  lib/hintdxrr.f90
  lib/hintdxrr9.f90
  lib/hintdxrr10.f90
  lib/hintdyn.f90
  lib/hintdyncq.f90
  lib/hintrxcq.f90
  lib/hintrxgrid.f90
  lib/hintrxgrid9.f90
  lib/hintrxgrid10.f90
  lib/hintwidecq.f90
  lib/hintwidedx.f90
  lib/image.f90
  lib/indexx.f90
  lib/init_random_seed.f90
  lib/interleave63.f90
  lib/interleave9.f90
  lib/inter_wspr.f90
  lib/iso_c_utilities.f90
  lib/jt65_decode.f90
  lib/jt65_mod2.f90
  lib/jt65_mod4.f90
  lib/jt65_mod5.f90
  lib/jt65_mod6.f90
  lib/jt65_mod8.f90
  lib/jt65_mod9.f90
  lib/jt65_mod10.f90
  lib/jt65_mod11.f90
  lib/jt10_decode.f90  
  lib/jt9_decode.f90
  lib/jt9s_decode.f90
  lib/jt9_mod1.f90
  lib/jt9fano.f90
  lib/mixlpf.f90
  lib/morse.f90
  lib/move.f90
  lib/msgparser.f90
  lib/options.f90
  lib/osd174.f90
# CE3TSK: lib/ft4/osd4_174_91.f90 was here - FT4 now uses the packed osd174_91 below
# (DECODER_IMPROVEMENTS item 42, identical output, 3.8x faster). Restore this line to go back.
  lib/ft8v2/osd174_91.f90
  lib/wsprd/osdwspr.f90
  lib/packjt.f90
  lib/ft8v2/packjt77.f90
  lib/ft8v2/packjt77sd.f90
  lib/partint.f90
  lib/ft4/partintft4.f90
  lib/partintft8.f90
  lib/pctile.f90
  lib/peakdt10.f90
  lib/peakdt9.f90
  lib/peakup.f90
  lib/polyfit.f90
  lib/process_dd.f90
  lib/prog_args.f90
  lib/readwav.f90
  lib/rms_augap.f90
  lib/savec2.f90
  lib/sec_midn.f90
  lib/searchcalls.f90
  lib/shell.f90
  lib/sleep_msec.f90
  lib/slope.f90
  lib/smo.f90
  lib/smo121.f90   # CE3TSK: from WSJT-X 3.0.2, needed by the SuperFox sync search
  lib/softsym.f90
  lib/softsym9s.f90
  lib/softsym10.f90
  lib/splitmsg.f90
  lib/splitmsgdupe.f90
  lib/splitdupecq.f90
  lib/splitmsgcq.f90
  lib/stdmsg.f90
  lib/subtract9.f90
  lib/subtract9s.f90
  lib/subtract10.f90
  lib/subtract65.f90
  lib/ft4/subtractft4.f90
  lib/ft8v2/subtractft8.f90
  lib/sun.f90
  lib/symspec.f90
  lib/symspec10.f90
  lib/symspec2.f90
  lib/symspec65.f90
  lib/ft4/sync4d.f90
  lib/sync10.f90
  lib/sync65.f90
  lib/sync8.f90
  lib/sync8d.f90
  lib/sync9.f90
  lib/sync9s.f90
  lib/timer_C_wrapper.f90
  lib/timer_impl.f90
  lib/timer_module.f90
#  lib/timf2.f90
  lib/to_contest_msg.f90
  lib/tone8.f90
  lib/tone8myc.f90
  lib/tonesd.f90
  lib/twkfreq.f90
  lib/twkfreq1.f90
  lib/wav12.f90
  lib/wavhdr.f90
  lib/xcor.f90
  lib/watterson.f90
  lib/wavhdr.f90
  lib/wqencode.f90
  lib/wspr_downsample.f90
  lib/zplot9.f90
# CE3TSK: SuperFox receive (SuperHound), from WSJT-X 3.0.2 lib/superfox (SUPERFOX_PLAN.md).
# The receiver: sfox_mod, qpc_mod, sfrx_sub (two entries: sfrx_core, which the decoder process
# calls with the band as reals, and sfrx_sub, the sfrx tool's, with 16-bit samples), sfox_ana,
# sfox_remove_tone, qpc_sync, qpc_sync3 (the last step's three windows), twkfreq2, sfox_demod, sfox_pctile (its medians),
# qpc_likelihoods2, qpc_decode2, qpc_snr, sfox_unpack. The rest only serves the test tool sfoxsim, which makes SuperFox
# audio: jtdx does not transmit it.
  lib/superfox/sfox_mod.f90
  lib/superfox/qpc/qpc_mod.f90
  lib/superfox/julian.f90
  lib/superfox/sfrx_sub.f90
  lib/superfox/sfox_ana.f90
  lib/superfox/sfox_remove_tone.f90
  lib/superfox/qpc_sync.f90
  lib/superfox/qpc_sync3.f90
  lib/superfox/twkfreq2.f90
  lib/superfox/sfox_demod.f90
  lib/superfox/sfox_pctile.f90
  lib/superfox/qpc_likelihoods2.f90
  lib/superfox/qpc_decode2.f90
  lib/superfox/qpc_snr.f90
  lib/superfox/sfox_unpack.f90
  lib/superfox/foxgen2.f90
  lib/superfox/sfox_assemble.f90
  lib/superfox/sfox_pack.f90
  lib/superfox/sfox_gen_gfsk.f90
  lib/superfox/ran1.f90
  lib/superfox/watterson_sf.f90
  )

# CE3TSK 2026-11-30 (TODO.md 3.-322, MSK144_PLAN.md 5g): MSK144's fast frequency searches give back the numbers of
# WSJT-X's own searches bit for bit - as long as the compiler fuses no multiply-add. A fused one rounds once where the
# text rounds twice, and it would fuse other products in the fast searches' layout than in WSJT-X's (the default on
# Apple Silicon, and on a PC built with -march=native): last bits differ. So the two fast searches are compiled
# without fusing, and so are WSJT-X's two with tweak1 - what test/fortran/msk_fast_search holds them to. On a build
# that fuses nothing anyway, every ordinary PC build, the flag changes nothing.
# test/msk144_corrections.sh (the five files compiled with fusing allowed), test/msk144_wiring.sh
if (CMAKE_Fortran_COMPILER_ID MATCHES "GNU")
  set_source_files_properties (
    lib/msk144/msk144_fast_search.f90
    lib/msk144/msk40_fast_search.f90
    lib/msk144/msk144_freq_search.f90
    lib/msk144/msk40_freq_search.f90
    lib/msk144/tweak1.f90
    PROPERTIES COMPILE_FLAGS -ffp-contract=off)
endif ()

# CE3TSK 2026-12-26 (TODO.md 3.-431, Q65_PLAN.md 8s, decision 47 - the finding of the code review of F): the same for
# Q65's F. Its search for the sync symbols (lib/q65/q65_fast.f90) gives back the numbers of WSJT-X's own (lib/q65/q65.f90)
# bit for bit - as long as the compiler fuses no multiply-add: in F's layout it fuses the product that is taken off
# each sum, in WSJT-X's loop it does not (reproduced on a build with -march=x86-64-v3: every such search not the
# same). So F's file and WSJT-X's are compiled without fusing. On a build that fuses nothing anyway - every build
# that is published or deployed - the flag changes nothing.
# test/q65_fusing.sh (the two files compiled with fusing allowed), test/q65_wiring.sh
if (CMAKE_Fortran_COMPILER_ID MATCHES "GNU")
  set_source_files_properties (
    lib/q65/q65_fast.f90
    lib/q65/q65.f90
    PROPERTIES COMPILE_FLAGS -ffp-contract=off)
endif ()
# CE3TSK 2026-12-26 (TODO.md 3.-432, Q65_PLAN.md 8t): and F's belief propagation, which is C, since it runs on 64-bit
# ARM too: there a compiler may fuse a product with a sum unasked, across the vector operations as well (gcc 13 does
# not in this file; the flag is for the others). On an ordinary PC build it changes nothing. test/arm/q65_arm.py
if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  set_source_files_properties (lib/q65/q65_fast.c PROPERTIES COMPILE_FLAGS -ffp-contract=off)
endif ()

# CE3TSK 2026-12-30 (TODO.md 3.-447): FT8's neural network. Its weights are compiled into the decoder (lib/ft8nn.c), so a
# file that is missing or not the one the code was tested with has to stop the build: 3.4 MB of wrong numbers would decode
# nothing and say nothing. ft8nn_avx2.c is the same arithmetic for processors with AVX2 and FMA, chosen when the program
# runs; it is compiled only where the build is for a 64-bit PC (asked of the compiler: a Mac may build for either).
set (ft8nn_weights "${CMAKE_CURRENT_SOURCE_DIR}/lib/ft8nn.weights")
if (NOT EXISTS "${ft8nn_weights}")
  message (FATAL_ERROR "lib/ft8nn.weights is missing: the weights of FT8's neural network")
endif ()
file (MD5 "${ft8nn_weights}" ft8nn_md5)
if (NOT ft8nn_md5 STREQUAL "ab98a7d84541038584fb0a41a9ccfaa6")
  message (FATAL_ERROR "lib/ft8nn.weights is not the file the program was tested with (MD5 ${ft8nn_md5})")
endif ()
# CE3TSK 2026-12-31 (TODO.md 3.-448): FT4's and FT2's, the same code once more (lib/ft4nn.c) and weights of our own
set (ft4nn_weights "${CMAKE_CURRENT_SOURCE_DIR}/lib/ft4nn.weights")
if (NOT EXISTS "${ft4nn_weights}")
  message (FATAL_ERROR "lib/ft4nn.weights is missing: the weights of FT4's and FT2's neural network")
endif ()
file (MD5 "${ft4nn_weights}" ft4nn_md5)
if (NOT ft4nn_md5 STREQUAL "0a599468b81258816caf9e4ff78b1b17")
  message (FATAL_ERROR "lib/ft4nn.weights is not the file the program was tested with (MD5 ${ft4nn_md5})")
endif ()
include (CheckCSourceCompiles)
set (ft8nn_avx2 "-mavx2 -mfma")
if (WIN32)
  # gcc does not align vectors of 32 bytes on Windows' stack (its bug 54412) and moves them as if it did: a crash. The file's own
  # have 16 there, but -O3 makes wider ones of plain loops unless it is told not to.
  set (ft8nn_avx2 "${ft8nn_avx2} -mprefer-vector-width=128")
endif ()
set (CMAKE_REQUIRED_FLAGS "${ft8nn_avx2}")
check_c_source_compiles ("#ifndef __x86_64__\n#error not a 64-bit PC\n#endif\nint main (void) { return __builtin_cpu_supports (\"avx2\") ? 0 : 1; }" FT8NN_HAVE_AVX2)
unset (CMAKE_REQUIRED_FLAGS)
set (ft8nn_defines "FT8NN_WEIGHTS=\"${ft8nn_weights}\"")
set (ft4nn_defines "FT8NN_WEIGHTS=\"${ft4nn_weights}\"")
if (FT8NN_HAVE_AVX2)
  list (APPEND ft8nn_defines FT8NN_AVX2)
  list (APPEND ft4nn_defines FT8NN_AVX2)
  set_source_files_properties (lib/ft8nn_avx2.c lib/ft4nn_avx2.c PROPERTIES COMPILE_FLAGS "-O3 ${ft8nn_avx2}")
endif ()
set_source_files_properties (lib/ft8nn_any.c lib/ft4nn_any.c PROPERTIES COMPILE_FLAGS -O3)
set_source_files_properties (lib/ft8nn.c PROPERTIES COMPILE_DEFINITIONS "${ft8nn_defines}" OBJECT_DEPENDS "${ft8nn_weights}")
set_source_files_properties (lib/ft4nn.c PROPERTIES COMPILE_DEFINITIONS "${ft4nn_defines}" OBJECT_DEPENDS "${ft4nn_weights}")

# CE3TSK 2026-12-07 (JTTY_PLAN.md step 0): WSJT-X's own flag for this file of its - the table of 65536 sines is one
# array constructor, and GNU Fortran's limit when none is given is one entry below that (WSJT-X 3.3.0-beta11,
# CMake/Sources.cmake: "-fmax-array-constructor=65536"). test/jtty_wiring.sh
if (CMAKE_Fortran_COMPILER_ID MATCHES "GNU")
  set_source_files_properties (lib/jtty/waveform_kernels.f90 PROPERTIES COMPILE_FLAGS -fmax-array-constructor=65536)
endif ()

set (ka9q_CSRCS
  lib/ftrsd/decode_rs.c
  lib/ftrsd/encode_rs.c
  lib/ftrsd/init_rs.c
  )
set_source_files_properties (${ka9q_CSRCS} PROPERTIES COMPILE_FLAGS -Wno-sign-compare)

set (wsjt_CSRCS
  ${ka9q_CSRCS}
  lib/ftrsd/ftrsd2.c
  lib/sgran.c
  lib/gran.c
  lib/igray.c
  lib/init_random_seed.c
  lib/wsprd/nhash.c
  lib/tab.c
  lib/usleep.c
  lib/wrapkarn.c
# CE3TSK: the SuperFox polar code (127,50) over GF(128) by Nico Palermo IV3NWV, from WSJT-X
# 3.0.2 lib/superfox/qpc, unchanged (GPL v3). np_qpc.c keeps its work arrays in file-static
# storage: single-threaded use only, never from the FT8 slice threads. WSJT-X's
# qpc_n127k50q128.c - the code's DEFINITION, whose author reserves its tables - is NOT part of
# this program: qpc_measured.c holds the definition as measured from one transmission of
# WSJT-X's own transmit tool (lib/superfox/qpc/measured/, and the file's own text; README.md).
# qpc_ap.c is this program's own: np_qpc.c's decoder called with message symbols that are known
# (the receiver's a-priori pass, lib/superfox/qpc_decode2.f90). qpc_scl.c is this program's own as well:
# a CRC-aided successive-cancellation LIST decoder with candidate sets for the Hound slots (the pool pass).
  lib/superfox/qpc/dbgprintf.c
  lib/superfox/qpc/nhash2.c
  lib/superfox/qpc/np_qpc.c
  lib/superfox/qpc/np_rnd.c
  lib/superfox/qpc/qpc_ap.c
  lib/superfox/qpc/qpc_fwht.c
  lib/superfox/qpc/qpc_measured.c
  lib/superfox/qpc/qpc_scl.c
  lib/superfox/qpc/qpc_subs.c
# CE3TSK 2026-12-01 (Q65_PLAN.md step 0): the Q65 codec - the Q-ary repeat-accumulate code (15,65) over GF(64) and
# its decoder by Nico Palermo IV3NWV (the qracodes project, GPL v3 or later), from WSJT-X 3.3.0-beta11
# lib/qra/q65, unchanged; q65.c includes fadengauss.c and fadenlorentz.c, the two fading models' tables.
# q65_subs.c is WSJT-X's bridge to Fortran. ft8_tsan.c (WSJT-X's lib/ft8var): the marks WSJT-X's Fortran sets
# around FFT planning for a thread-sanitizer build - empty routines otherwise, and the Q65 files call two of them.
  lib/q65/q65.c
  lib/q65/q65_subs.c
  lib/q65/qracodes.c
  lib/q65/q65_fast.c
# CE3TSK 2026-12-30 (TODO.md 3.-447): FT8's neural network - see the block below that names its weights
  lib/ft8nn.c
  lib/ft8nn_any.c
  lib/ft8nn_avx2.c
# CE3TSK 2026-12-31 (TODO.md 3.-448): and FT4's and FT2's
  lib/ft4nn.c
  lib/ft4nn_any.c
  lib/ft4nn_avx2.c
  lib/q65/qra15_65_64_irr_e23.c
  lib/q65/npfwht.c
  lib/q65/pdmath.c
  lib/q65/normrnd.c
  lib/q65/ft8_tsan.c
  )

set (wsjt_qt_UISRCS
  wf_palette_design_dialog.ui
  )

set (wsprsim_CSRCS
  lib/wsprd/wsprsim.c
  lib/wsprd/wsprsim_utils.c
  lib/wsprd/wsprd_utils.c
  lib/wsprd/fano.c
  lib/wsprd/tab.c
  lib/wsprd/nhash.c
  )

set (wsprd_CSRCS
  lib/wsprd/wsprd.c
  lib/wsprd/wsprsim_utils.c
  lib/wsprd/wsprd_utils.c
  lib/wsprd/fano.c
  lib/wsprd/jelinek.c
  lib/wsprd/tab.c
  lib/wsprd/nhash.c
  lib/init_random_seed.c
  )

set (wsjtx_UISRCS
  mainwindow.ui
  altlayout.ui   # CE3TSK 2026-10-20: View > Alternative layout, the placeholders
  about.ui
  widegraph.ui
  fastgraph.ui
  logqso.ui
  Configuration.ui
  )

set (message_aggregator_CXXSRCS
  MessageServer.cpp
  MessageAggregator.cpp
  )

set (UDPDaemon_CXXSRCS
  NetworkMessage.cpp
  MessageServer.cpp
  Radio.cpp
  UDPDaemon.cpp
  )

set (all_CXXSRCS
  ${wsjt_CXXSRCS}
  ${wsjt_qt_CXXSRCS}
  ${wsjt_qtmm_CXXSRCS}
  ${jt9_CXXSRCS}
  ${wsjtx_CXXSRCS}
  ${message_aggregator_CXXSRCS}
  ${UDPDaemon_CXXSRCS}
  )

set (all_C_and_CXXSRCS
  ${wsjt_CSRCS}
  ${wsprsim_CSRCS}
  ${wsprd_CSRCS}
  ${all_CXXSRCS}
  )

set (message_aggregator_STYLESHEETS
  qss/default.qss
  )

set (TOP_LEVEL_RESOURCES
  cty.dat
  lotw-user-activity.csv
  us-license-states.txt   # CE3TSK 2026-10-03: tools/make_license_states.py, from the FCC's licence file
  ybdxpi.txt   # CE3TSK 2026-11-04: the YBDXPI members, https://contest.ybdxpi.net/ft8/software/udc-files/
  dmc-members.txt   # CE3TSK 2026-12-29, TODO.md 3.-445: the Digital Modes Club's members, https://digitalmodes.club/dmc-members.txt
  dmc-stations.txt   # (2026-12-29, TODO.md 3.-446) and its stations, https://digitalmodes.club/dmc-stations.txt
  sat.dat   # CE3TSK 2026-11-13 (TODO.md 3.-247): the Log QSO's satellites, WSJT-X 3.0.2's (GPL-3.0), ":/sat.dat"
  geodata/worldmap.bin   # CE3TSK 2026-11-16 (TODO.md 3.-260): the Reception map's world, Natural Earth (public domain), geodata/make_world_map.py, ":/worldmap.bin"
  icons/Darwin/jtdx.iconset/icon_128x128.png
  contrib/decpasses.png
  contrib/dtrange.png
  contrib/support_cup_dark.png    # CE3TSK: the cup alone, for the menu bar corner
  contrib/support_cup_light.png   # CE3TSK: the same for the light style
  )

# CE3TSK: the About dialog's Ko-fi button carries its words as ARTWORK, so a translated button
# is a translated file: tools/make_support_button.py draws support_<tag>_{dark,light}.png for
# every language, and about.cpp asks the catalogue for the tag. Globbed rather than listed - the
# set changes whenever a language is added, and a name typed by hand into a 40-entry list would
# fail as a blank image at run time instead of at build time.
file (GLOB SUPPORT_BUTTONS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} contrib/support*_dark.png contrib/support*_light.png)
list (REMOVE_ITEM SUPPORT_BUTTONS contrib/support_cup_dark.png contrib/support_cup_light.png)
list (LENGTH SUPPORT_BUTTONS n_support_)
if (n_support_ LESS 2)
  message (SEND_ERROR "no Ko-fi button artwork in contrib/ - run tools/make_support_button.py")
endif ()
list (APPEND TOP_LEVEL_RESOURCES ${SUPPORT_BUTTONS})

set (PALETTE_FILES
  Palettes/Banana.pal
  Palettes/Blue1.pal
  Palettes/Blue2.pal
  Palettes/Blue3.pal
  Palettes/Brown.pal
  Palettes/Cyan1.pal
  Palettes/Cyan2.pal
  Palettes/Cyan3.pal
  Palettes/Default.pal
  Palettes/Default16.pal
  Palettes/Digipan.pal
  Palettes/Fldigi.pal
  Palettes/Gray1.pal
  Palettes/Gray2.pal
  Palettes/Green1.pal
  Palettes/Green2.pal
  Palettes/Jungle.pal
  Palettes/Linrad.pal
  Palettes/Negative.pal
  Palettes/Orange.pal
  Palettes/Pink.pal
  Palettes/Rainbow.pal
  Palettes/Scope.pal
  Palettes/Sunburst.pal
  Palettes/VK4BDJ.pal
  Palettes/W9MDB.pal
  Palettes/YL2KF.pal
  Palettes/YO2MAX.pal
  Palettes/Yellow1.pal
  Palettes/Yellow2.pal
  Palettes/ZL1FZ.pal
)

if (APPLE)
  set (WSJTX_ICON_FILE ${CMAKE_PROJECT_NAME}.icns)
  set (ICONSRCS
    icons/Darwin/${CMAKE_PROJECT_NAME}.iconset/icon_16x16.png
    icons/Darwin/${CMAKE_PROJECT_NAME}.iconset/icon_16x16@2x.png
    icons/Darwin/${CMAKE_PROJECT_NAME}.iconset/icon_32x32.png
    icons/Darwin/${CMAKE_PROJECT_NAME}.iconset/icon_32x32@2x.png
    icons/Darwin/${CMAKE_PROJECT_NAME}.iconset/icon_128x128.png
    icons/Darwin/${CMAKE_PROJECT_NAME}.iconset/icon_128x128@2x.png
    icons/Darwin/${CMAKE_PROJECT_NAME}.iconset/icon_256x256.png
    icons/Darwin/${CMAKE_PROJECT_NAME}.iconset/icon_256x256@2x.png
    icons/Darwin/${CMAKE_PROJECT_NAME}.iconset/icon_512x512.png
    icons/Darwin/${CMAKE_PROJECT_NAME}.iconset/icon_512x512@2x.png
    )
  add_custom_command (
    OUTPUT ${WSJTX_ICON_FILE}
    COMMAND iconutil -c icns --output "${CMAKE_BINARY_DIR}/${WSJTX_ICON_FILE}" "${CMAKE_SOURCE_DIR}/icons/Darwin/${CMAKE_PROJECT_NAME}.iconset"
    DEPENDS ${ICONSRCS}
    COMMENT "Building Icons"
    )
else ()
  set (WSJTX_ICON_FILE icons/windows-icons/jtdx.ico)
endif (APPLE)

set_source_files_properties (${WSJTX_ICON_FILE} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

if (WSJT_QDEBUG_IN_RELEASE)
  # context info in Qt message handler in release configuration
  set_property (DIRECTORY APPEND PROPERTY
    COMPILE_DEFINITIONS $<$<NOT:$<CONFIG:Debug>>:QT_MESSAGELOGCONTEXT>
    )
else (WSJT_QDEBUG_IN_RELEASE)
  # disable Qt trace and warning messages from release configurations
  set_property (DIRECTORY APPEND PROPERTY
    COMPILE_DEFINITIONS $<$<NOT:$<CONFIG:Debug>>:QT_NO_DEBUG_OUTPUT;QT_NO_WARNING_OUTPUT>
    )
endif (WSJT_QDEBUG_IN_RELEASE)

set_property (SOURCE ${all_C_and_CXXSRCS} APPEND_STRING PROPERTY COMPILE_FLAGS " -include wsjtx_config.h")
set_property (SOURCE ${all_C_and_CXXSRCS} APPEND PROPERTY OBJECT_DEPENDS wsjtx_config.h)

if (WIN32)
  # generate the OmniRig COM interface source
  find_program (DUMPCPP dumpcpp)
  if (DUMPCPP-NOTFOUND)
    message (FATAL_ERROR "dumpcpp tool not found")
  endif (DUMPCPP-NOTFOUND)
  execute_process (
    COMMAND ${DUMPCPP} -getfile {4FE359C5-A58F-459D-BE95-CA559FB4F270}
    OUTPUT_VARIABLE AXSERVER
    OUTPUT_STRIP_TRAILING_WHITESPACE
    )
  string (STRIP "${AXSERVER}" AXSERVER)
  if (NOT AXSERVER)
    message (FATAL_ERROR "You need to install OmniRig on this computer")
  endif (NOT AXSERVER)
  string (REPLACE "\"" "" AXSERVER ${AXSERVER})
  file (TO_CMAKE_PATH ${AXSERVER} AXSERVERSRCS)
endif (WIN32)


#
# decide on platform specifc packing and fixing up
#
if (APPLE)
  set (WSJTX_BUNDLE_VERSION ${wsjtx_VERSION})

  # make sure CMAKE_INSTALL_PREFIX ends in /
  string (LENGTH "${CMAKE_INSTALL_PREFIX}" LEN)
  math (EXPR LEN "${LEN} -1" )
  string (SUBSTRING "${CMAKE_INSTALL_PREFIX}" ${LEN} 1 ENDCH)
  if (NOT "${ENDCH}" STREQUAL "/")
    set (CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}/")
  endif ()
endif (APPLE)


#
# find some useful tools
#
include (CheckTypeSize)
include (CheckSymbolExists)
include (generate_version_info)


find_program(CTAGS ctags)
find_program(ETAGS etags)

#
# Boost
#
if (WIN32)
  set (Boost_USE_STATIC_LIBS OFF)
endif ()
find_package (Boost 1.63 REQUIRED)

#
# OpenMP
#
find_package (OpenMP)

#
# fftw3 single precision library
#
find_package (FFTW3 COMPONENTS single threads REQUIRED)

#
# libhamlib setup
#
#set (hamlib_STATIC 1)
find_package (Hamlib REQUIRED)
find_program (RIGCTL_EXE rigctl)
find_program (RIGCTLD_EXE rigctld)
find_program (RIGCTLCOM_EXE rigctlcom)

# CE3TSK: these three are hamlib's own utilities - hamlib's "make install" puts them in
# /usr/local/bin alongside libhamlib; JTDX only finds them and re-installs them as *-jtdx.
# They are optional to the BUILD but not to the product: JTDX needs rigctld for the
# "Hamlib NET rigctl" rig type, and tools/make_appimage.sh bundles all three.
#
# find_program leaves <VAR>-NOTFOUND when it misses, and the install (PROGRAMS) rules below
# then try to install that literal string, so the build fails at install time with
#   file INSTALL cannot find ".../RIGCTL_EXE-NOTFOUND"
# which says nothing about the real cause. That failure is WANTED - a missing utility must
# not be skipped silently, or the product ships without a working "Hamlib NET rigctl" rig
# type and nobody notices until a user hits it. Warn here as well, at configure time, so the
# later failure is easy to explain (operator, 2026-09-08).
foreach (rigctl_var_ RIGCTL_EXE RIGCTLD_EXE RIGCTLCOM_EXE)
  if (NOT ${rigctl_var_})
    message (WARNING
      "${rigctl_var_} not found. The matching hamlib utility will be MISSING from the install "
      "and from any AppImage built from it, so the \"Hamlib NET rigctl\" rig type will not work. "
      "Install hamlib's command line utilities (they come with libhamlib), then re-run cmake "
      "with -U${rigctl_var_} - find_program caches its result, so a plain re-run will not "
      "search again.")
  endif ()
endforeach ()

# CE3TSK: HamlibTransceiver lowers hamlib's read cache timeout at open, but only when the
# API is there. Both checks below were inherited from WSJT-X and had been answering "no" on
# every machine, whatever hamlib was installed, because neither was given what it needs:
#
#   check_symbol_exists   COMPILES *and LINKS* a test program -> needs the header on the
#                         include path and libhamlib on the link line, or it fails with
#                         "undefined reference to rig_set_cache_timeout_ms".
#   check_type_size       takes its headers from CMAKE_EXTRA_INCLUDE_FILES, NOT from
#                         CMAKE_REQUIRED_INCLUDES -> without it the enumerator is never
#                         visible and the answer is "no" even on an old hamlib that has it.
#
# Link ${Hamlib_LIBRARIES}, not ${Hamlib_LIBRARY}: FindHamlib.cmake deliberately adds the
# platform extras to the plural one (m;dl here, Usb;ws2_32 for the MinGW win64 build, or the
# pkg-config static ldflags). The singular is the bare libhamlib path and links only because
# hamlib happens to be shared here - it would fail again for a static or win64 build.
# Results are cached: re-run cmake with -UHAVE_HAMLIB_CACHING -UHAMLIB_OLD_CACHING to probe
# again.
set (CMAKE_REQUIRED_INCLUDES ${Hamlib_INCLUDE_DIR})
set (CMAKE_REQUIRED_LIBRARIES ${Hamlib_LIBRARIES})
set (CMAKE_EXTRA_INCLUDE_FILES "hamlib/rig.h")
check_type_size (CACHE_ALL HAMLIB_OLD_CACHING)
check_symbol_exists (rig_set_cache_timeout_ms "hamlib/rig.h" HAVE_HAMLIB_CACHING)
unset (CMAKE_EXTRA_INCLUDE_FILES)
unset (CMAKE_REQUIRED_INCLUDES)
unset (CMAKE_REQUIRED_LIBRARIES)

find_package (Usb REQUIRED)


#
# Qt5 setup
#

# Widgets finds its own dependencies.
find_package (Qt5 COMPONENTS Widgets SerialPort Multimedia LinguistTools WebSockets REQUIRED)
# CE3TSK 2026-11-24 (TODO.md 3.-283, stage 4): Club Log's users file comes as a ZIP - inflated with zlib (clublogusers.cpp).
# zlib 1.4 built in (the operator: "Build it in"), in contrib/zlib/ beside the other third-party code: the release's files
# unaltered, contrib/zlib/JTDX_CONTEST.txt says which and from where. The same zlib on every system, nothing to install
# for it. Z_PREFIX makes every name z_... - PUBLIC, so what links it (jtdx, the harness through jtdx's flags) asks for
# those names: this copy never meets the zlib Qt itself is linked with.
add_library (jtdx_zlib STATIC
  contrib/zlib/adler32.c contrib/zlib/crc32.c contrib/zlib/deflate.c contrib/zlib/inffast.c
  contrib/zlib/inflate.c contrib/zlib/inftrees.c contrib/zlib/trees.c contrib/zlib/zutil.c)
target_compile_definitions (jtdx_zlib PUBLIC Z_PREFIX)

if (WIN32)
  add_definitions (-DQT_NEEDS_QTMAIN)
  find_package (Qt5AxContainer REQUIRED)
endif (WIN32)

#
# sub-directories
#
add_subdirectory (samples)
if (WSJT_GENERATE_DOCS)
  add_subdirectory (doc)
endif (WSJT_GENERATE_DOCS)

#
# C & C++ setup
#
set (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra")

set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -fexceptions -frtti")

if (NOT APPLE)
  set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-pragmas")
  if (${OPENMP_FOUND})
    if (OpenMP_C_FLAGS)
      set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_C_FLAGS}")
      set (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
    endif ()
  endif ()
  set (CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -fdata-sections -ffunction-sections")
  set (CMAKE_C_FLAGS_MINSIZEREL "${CMAKE_C_FLAGS_MINSIZEREL} -fdata-sections -ffunction-sections")
  set (CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -fdata-sections -ffunction-sections")
  set (CMAKE_CXX_FLAGS_MINSIZEREL "${CMAKE_CXX_FLAGS_MINSIZEREL} -fdata-sections -ffunction-sections")
endif (NOT APPLE)

if (WIN32)
  set (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fno-keep-inline-dllexport")
endif (WIN32)
if (APPLE AND ${CMAKE_CXX_COMPILER_ID} STREQUAL "Clang")
  set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -stdlib=libc++")
else ()
  set (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -pthread")
  set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --std=gnu++11 -pthread")
endif ()


#
# Fortran setup
#
set (General_FFLAGS "-Wall -Wno-conversion -fno-second-underscore")

# FFLAGS depend on the compiler
get_filename_component (Fortran_COMPILER_NAME ${CMAKE_Fortran_COMPILER} NAME)

if (Fortran_COMPILER_NAME MATCHES "gfortran.*")
  # gfortran

  # CMake compiler test is supposed to do this but doesn't yet
  if (CMAKE_OSX_DEPLOYMENT_TARGET)
    set (CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} -mmacosx-version-min=${CMAKE_OSX_DEPLOYMENT_TARGET}")
  endif (CMAKE_OSX_DEPLOYMENT_TARGET)
  if (CMAKE_OSX_SYSROOT)
    set (CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} -isysroot ${CMAKE_OSX_SYSROOT}")
  endif (CMAKE_OSX_SYSROOT)

  # CE3TSK 2026-12-26 (TODO.md 3.-324): the release build's bounds checks are JTDX_FORTRAN_BOUNDS_CHECK's (above).
  # With it ON the flags are, letter for letter, what they were when the checks were always compiled in.
  if (JTDX_FORTRAN_BOUNDS_CHECK)
    set (Fortran_release_bounds_check "-fbounds-check ")
  else ()
    set (Fortran_release_bounds_check "")
  endif ()
  message (STATUS "Fortran array bounds checks in a release build (JTDX_FORTRAN_BOUNDS_CHECK): ${JTDX_FORTRAN_BOUNDS_CHECK}")
  set (CMAKE_Fortran_FLAGS_RELEASE "${CMAKE_Fortran_FLAGS_RELEASE} ${Fortran_release_bounds_check}-funroll-all-loops -fno-f2c ${General_FFLAGS}")
  set (CMAKE_Fortran_FLAGS_DEBUG   "${CMAKE_Fortran_FLAGS_DEBUG} -fbounds-check -fno-f2c ${General_FFLAGS}")
elseif (Fortran_COMPILER_NAME MATCHES "ifort.*")
  # ifort (untested)
  set (CMAKE_Fortran_FLAGS_RELEASE "${CMAKE_Fortran_FLAGS_RELEASE} -f77rtl ${General_FFLAGS}")
  set (CMAKE_Fortran_FLAGS_DEBUG   "${CMAKE_Fortran_FLAGS_DEBUG} -f77rtl ${General_FFLAGS}")
elseif (Fortran_COMPILER_NAME MATCHES "g77")
  # g77
  set (CMAKE_Fortran_FLAGS_RELEASE "${CMAKE_Fortran_FLAGS_RELEASE} -funroll-all-loops -fno-f2c -m32 ${General_FFLAGS}")
  set (CMAKE_Fortran_FLAGS_DEBUG   "${CMAKE_Fortran_FLAGS_DEBUG} -fbounds-check -fno-f2c -m32 ${General_FFLAGS}")
else (Fortran_COMPILER_NAME MATCHES "gfortran.*")
  message ("CMAKE_Fortran_COMPILER full path: " ${CMAKE_Fortran_COMPILER})
  message ("Fortran compiler: " ${Fortran_COMPILER_NAME})
  message ("No optimized Fortran compiler flags are known, we just try -O3...")
  set (CMAKE_Fortran_FLAGS_RELEASE "${CMAKE_Fortran_FLAGS_RELEASE} -O3 ${General_FFLAGS}")
  set (CMAKE_Fortran_FLAGS_DEBUG   "${CMAKE_Fortran_FLAGS_DEBUG} -fbounds-check ${General_FFLAGS}")
endif (Fortran_COMPILER_NAME MATCHES "gfortran.*")

# CE3TSK 2026-09-26: a non-debug build must optimise its Fortran. The blocks above only APPEND to
# CMAKE_Fortran_FLAGS_<CONFIG>, and the -O3 there comes from CMake's default when the cache is
# first made. The macOS build directory of rc08 and rc09 had those cache entries empty, so both
# DMGs shipped the decoder at gfortran's -O0: the same decodes, but about 3.3 times slower on one
# thread. It was found only because a user's own build of the same tag decoded far better. The
# last -O (or /O) option is the one the compiler obeys, so that is the one checked.
if (NOT is_debug_build)
  string (TOUPPER "${CMAKE_BUILD_TYPE}" build_type_upper)
  string (REGEX MATCHALL "(^|[ \t])[-/]O[^ \t]*" fortran_opt_flags
    " ${CMAKE_Fortran_FLAGS} ${CMAKE_Fortran_FLAGS_${build_type_upper}}")
  list (LENGTH fortran_opt_flags n_opt_flags)
  set (last_opt_flag)
  if (n_opt_flags GREATER 0)
    list (GET fortran_opt_flags -1 last_opt_flag)
    string (STRIP "${last_opt_flag}" last_opt_flag)
  endif ()
  if (NOT last_opt_flag OR last_opt_flag MATCHES "^[-/]O[d0]$")
    message (FATAL_ERROR
      "The ${CMAKE_BUILD_TYPE} build would compile the Fortran decoder without optimisation.\n"
      "  CMAKE_Fortran_FLAGS: '${CMAKE_Fortran_FLAGS}'\n"
      "  CMAKE_Fortran_FLAGS_${build_type_upper}: '${CMAKE_Fortran_FLAGS_${build_type_upper}}'\n"
      "The cached flags carry no optimisation level (or end in -O0), usually a CMakeCache.txt left "
      "from an earlier configure. Set one in this build directory, for example\n"
      "  cmake -DCMAKE_Fortran_FLAGS_${build_type_upper}=-O3 .\n"
      "or configure a new, empty build directory.")
  endif ()
endif ()


#
# Linker setup
#
if (NOT APPLE)
  set (CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -Wl,--gc-sections")
  set (CMAKE_EXE_LINKER_FLAGS_MINSIZEREL "${CMAKE_EXE_LINKER_FLAGS_MINSIZEREL} -Wl,--gc-sections")
endif (NOT APPLE)


#
# setup and test Fortran C/C++ interaction
#

include (FortranCInterface)
FortranCInterface_VERIFY (CXX)
FortranCInterface_HEADER (FC.h MACRO_NAMESPACE "FC_" SYMBOL_NAMESPACE "FC_"
  SYMBOLS
  grayline
  )


#
# sort out pre-requisites
#

#
# Setup RPATH so that built executable targets will run in both the
# build tree and the install location without having to set a
# (DYLD|LD)_LIBRARY_PATH override.
#

# use the full RPATH of the build tree
set (CMAKE_SKIP_BUILD_RPATH FALSE)

# when building, don't use the install RPATH, it will still be used
# later on in the install phase
set (CMAKE_BUILD_WITH_INSTALL_RPATH FALSE)

# set (CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}")

# add the automaticaly determined parts of the RPATH which point to
# directories outside of the build tree to the install RPATH
set (CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)

# the RPATH to be used when installing, but only if it's not a system
# directory
# list (FIND CMAKE_PLATFORM_IMPLICIT_LINK_DIRECTORIES "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}" isSystemDir)
# if ("${isSystemDir}" STREQUAL "-1")
#   set (CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}")
# endif ("${isSystemDir}" STREQUAL "-1")

set (QT_NEED_RPATH FALSE)
if (NOT "${QT_LIBRARY_DIR}" STREQUAL "/lib" AND NOT "${QT_LIBRARY_DIR}" STREQUAL "/usr/lib" AND NOT "${QT_LIBRARY_DIR}" STREQUAL "/lib64" AND NOT "${QT_LIBRARY_DIR}" STREQUAL "/usr/lib64")
  set (QT_NEED_RPATH TRUE)
endif ()

#
# stuff only qmake can tell us
#
get_target_property (QMAKE_EXECUTABLE Qt5::qmake LOCATION)
function (QUERY_QMAKE VAR RESULT)
  exec_program (${QMAKE_EXECUTABLE} ARGS "-query ${VAR}" RETURN_VALUE return_code OUTPUT_VARIABLE output)
  if (NOT return_code)
    file (TO_CMAKE_PATH "${output}" output)
    set (${RESULT} ${output} PARENT_SCOPE)
  endif (NOT return_code)
  message (STATUS "Asking qmake for ${RESULT} and got ${output}")
endfunction (QUERY_QMAKE)

query_qmake (QT_INSTALL_PLUGINS QT_PLUGINS_DIR)
query_qmake (QT_INSTALL_IMPORTS QT_IMPORTS_DIR)
query_qmake (QT_HOST_DATA QT_DATA_DIR)
set (QT_MKSPECS_DIR ${QT_DATA_DIR}/mkspecs)

# Tell CMake to run moc when necessary
set (CMAKE_AUTOMOC ON)

# don't use Qt "keywords" signal, slot, emit in generated files to
# avoid compatability issue with other libraries
# ADD_DEFINITIONS (-DQT_NO_KEYWORDS)
# ADD_DEFINITIONS (-DUNICODE)	#as per qmake

# As moc files are generated in the binary dir, tell CMake to always
# look for includes there:
set (CMAKE_INCLUDE_CURRENT_DIR ON)

# project definitions
add_definitions (-DQT5 -DCMAKE_BUILD -DBIGSYM=1)
if (CMAKE_HOST_UNIX)
  add_definitions (-DUNIX)
elseif (CMAKE_HOST_WIN32)
  add_definitions (-DWIN32)
endif ()

#
# source navigation
#
set (sources
  ${CMAKE_SOURCE_DIR}/*
  ${CMAKE_SOURCE_DIR}/logbook/*
  ${CMAKE_SOURCE_DIR}/lib/*
  )
add_custom_target (ctags COMMAND ${CTAGS} -o ${CMAKE_SOURCE_DIR}/tags -R ${sources})
add_custom_target (etags COMMAND ${ETAGS} -o ${CMAKE_SOURCE_DIR}/TAGS -R ${sources})


# Qt i18n
set (LANGUAGES
  en_US
  ru_RU
  et_EE
  es_ES
  hr_HR
  hu_HU
  fr_FR
  it_IT
  de_DE
  lv_LV
  nl_NL
  pl_PL
  pt_PT
  pt_BR
  zh_HK
  zh_CN
  ja_JP
  ko_KR
  ca_ES
  da_DK
  sv_SE
  )
foreach (lang_ ${LANGUAGES})
  file (TO_NATIVE_PATH translations/jtdx_${lang_}.ts ts_)
  list (APPEND TS_FILES ${ts_})
endforeach ()  

# CE3TSK: every catalogue that names its own Ko-fi artwork must actually have that artwork.
# about.cpp renders <img src=":/<tag>_dark.png"> from the tag the catalogue gives for "support",
# and a tag with no PNG behind it is a silently blank button in the About dialog - which is
# exactly how German and Korean shipped after they were added (fixed 2026-09-08). A catalogue
# that leaves the tag untranslated is fine and deliberate: it falls back to the English pair.
foreach (lang_ ${LANGUAGES})
  file (READ ${CMAKE_CURRENT_SOURCE_DIR}/translations/jtdx_${lang_}.ts ts_text_)
  # the <extracomment> that explains the tag sits between <source> and <translation>, so it has
  # to be allowed for here - a pattern that only tolerated whitespace matched nothing at all and
  # made this whole check a no-op, which is the very failure it exists to catch.
  if (ts_text_ MATCHES "<source>support</source>[^<]*(<extracomment>[^<]*</extracomment>[^<]*)?<translation[^>]*>([^<]+)</translation>")
    set (tag_ ${CMAKE_MATCH_2})
    foreach (variant_ dark light)
      if (NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/contrib/${tag_}_${variant_}.png)
        message (SEND_ERROR
          "jtdx_${lang_}.ts asks for Ko-fi artwork contrib/${tag_}_${variant_}.png, which does not"
          " exist - add the wordmark to tools/make_support_button.py and re-run it")
      endif ()
    endforeach ()
  endif ()
  unset (ts_text_)
endforeach ()
if (UPDATE_TRANSLATIONS)
  message (STATUS "UPDATE_TRANSLATIONS option is set.")
  qt5_create_translation (
    QM_FILES ${wsjt_qt_UISRCS} ${wsjtx_UISRCS} ${wsjt_qt_CXXSRCS} ${wsjtx_CXXSRCS}
    jttytransmit.cpp      # CE3TSK 2026-12-07 (JTTY step 2a, its review): the one file of wsjt_jtty with strings of its own
    jttymacros.cpp widgets/JttyMacroEditor.cpp      # (step 2b) and these two: the macros' words, WSJT-X's editor
    ${TS_FILES}
    OPTIONS -source-language en_US
    )
else ()
  qt5_add_translation (QM_FILES ${TS_FILES})
endif ()
add_custom_target (translations DEPENDS ${QM_FILES})
set_property (DIRECTORY PROPERTY CLEAN_NO_CUSTOM TRUE)
# do this after i18n to stop lupdate walking the boost tree which it
# chokes on
if (Boost_FOUND)
  include_directories (${Boost_INCLUDE_DIRS})
endif ()

# embedded resources
function (add_resources resources path)
  foreach (resource_file_ ${ARGN})
    get_filename_component (name_ ${resource_file_} NAME)
    if (IS_ABSOLUTE "${resource_file_}")
      file (TO_NATIVE_PATH ${resource_file_} source_)
    else ()
      file (TO_NATIVE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/${resource_file_} source_)
    endif ()
    file (TO_NATIVE_PATH ${path}/${name_} dest_)
    set (resources_ "${resources_}\n    <file alias=\"${dest_}\">${source_}</file>")
    set (${resources} ${${resources}}${resources_} PARENT_SCOPE)
  endforeach (resource_file_ ${ARGN})
endfunction (add_resources resources path)

add_resources (wsjtx_RESOURCES "" ${TOP_LEVEL_RESOURCES})
add_resources (wsjtx_RESOURCES /Palettes ${PALETTE_FILES})
add_resources (wsjtx_RESOURCES /Translations ${QM_FILES})

configure_file (jtdx.qrc.in jtdx.qrc @ONLY)


# UI generation
qt5_wrap_ui (wsjt_qt_GENUISRCS ${wsjt_qt_UISRCS})
qt5_wrap_ui (wsjtx_GENUISRCS ${wsjtx_UISRCS})

# Resource generation
qt5_add_resources (wsjtx_RESOURCES_RCC 
  ${CMAKE_BINARY_DIR}/jtdx.qrc
  contrib/QDarkStyleSheet/qdarkstyle/dark/darkstyle.qrc
)

# AX COM servers
if (WIN32)
  include (QtAxMacros)
  wrap_ax_server (GENAXSRCS ${AXSERVERSRCS})
endif (WIN32)


#
# targets
#

# build a library of package functionality (without and optionally with OpenMP support)
add_library (wsjt_cxx STATIC ${wsjt_CSRCS} ${wsjt_CXXSRCS})

# CE3TSK: the Fortran code is compiled with the Fortran compiler's OpenMP flags. It used to get
# OpenMP_C_FLAGS, which are the C compiler's: empty on a Mac (Apple clang has no OpenMP, so
# omp_lib was skipped and omp_get_num_procs() became an implicit REAL), and clang syntax
# (-Xclang -fopenmp) that gfortran rejects should a libomp ever be found there. FindOpenMP only
# reports Fortran flags from CMake 3.9 (the minimum here is 3.7.2), hence the fallbacks: -fopenmp
# on a Mac, where the Fortran compiler is gfortran, else the C flags (GCC's are the same).
if (OpenMP_Fortran_FLAGS)
  set (wsjt_fortran_openmp_flags ${OpenMP_Fortran_FLAGS})
elseif (APPLE)
  set (wsjt_fortran_openmp_flags -fopenmp)
elseif (OpenMP_C_FLAGS)
  set (wsjt_fortran_openmp_flags ${OpenMP_C_FLAGS})
else ()
  set (wsjt_fortran_openmp_flags)
endif ()
separate_arguments (wsjt_fortran_openmp_flags)
function (wsjt_fortran_openmp target)
  foreach (_flag ${wsjt_fortran_openmp_flags})
    target_compile_options (${target} PRIVATE $<$<COMPILE_LANGUAGE:Fortran>:${_flag}>)
  endforeach ()
endfunction ()

# build an OpenMP variant of the Fortran library routines
add_library (wsjt_fort STATIC ${wsjt_FSRCS})
target_link_libraries (wsjt_fort  ${FFTW3_LIBRARIES})
# CE3TSK: compile the plain variant with the OpenMP flags too. gfortran looks for .mod files
# in the working directory - the build root, where this variant writes its modules - before
# any -I path, so the OpenMP variant would otherwise pick up modules compiled without the
# OpenMP directives (ft8_mod1's THREADPRIVATE dd8) and fail to compile. Both variants now
# produce identical module files and objects. The plain one is linked by the utility programs
# and, on a Mac, by jtdx itself (see its target_link_libraries below).
wsjt_fortran_openmp (wsjt_fort)
if (APPLE)
  # CE3TSK: and what links it then needs libgomp. By name, as for jtdxjt9: the link line already
  # carries gfortran's library directories, where a cached full path to libgomp would name a
  # Homebrew Cellar version directory that a gcc upgrade deletes.
  target_link_libraries (wsjt_fort gomp)
endif (APPLE)
# CE3TSK: and keep the plain variant's module files out of the build root - gfortran searches
# the working directory (the build root) before any -I path, so a plain module there that is
# one edit behind shadows the OpenMP variant's fresh one whenever a module changes.
set_target_properties (wsjt_fort PROPERTIES Fortran_MODULE_DIRECTORY ${CMAKE_BINARY_DIR}/fortran_modules)
file (MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/fortran_modules)
if (${OPENMP_FOUND} OR APPLE)
  add_library (wsjt_fort_omp STATIC ${wsjt_FSRCS})
  target_link_libraries (wsjt_fort_omp  ${FFTW3_LIBRARIES})
  wsjt_fortran_openmp (wsjt_fort_omp)
  set_target_properties (wsjt_fort_omp
    PROPERTIES
    Fortran_MODULE_DIRECTORY ${CMAKE_BINARY_DIR}/fortran_modules_omp
    )
  file (MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/fortran_modules_omp)
  if (APPLE)
    target_link_libraries (wsjt_fort_omp gomp)
  endif (APPLE)
endif (${OPENMP_FOUND} OR APPLE)

# build a library of package Qt functionality
add_library (wsjt_qt STATIC ${wsjt_qt_CXXSRCS} ${wsjt_qt_GENUISRCS} ${GENAXSRCS})
# set wsjtx_udp exports to static variants
target_compile_definitions (wsjt_qt PUBLIC UDP_STATIC_DEFINE)
target_link_libraries (wsjt_qt Hamlib::Hamlib Qt5::Widgets Qt5::Network Qt5::WebSockets)
#target_include_directories (wsjt_qt BEFORE PRIVATE ${hamlib_INCLUDE_DIRS})
if (WIN32)
  target_link_libraries (wsjt_qt Qt5::AxContainer Qt5::AxBase)
endif (WIN32)

add_library (wsjt_qtmm STATIC ${wsjt_qtmm_CXXSRCS} ${wsjt_qtmm_GENUISRCS})
target_link_libraries (wsjt_qtmm Qt5::Multimedia)

# CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a, the plan's decision 4 d): JTTY's C++ in a library of its own, built as
# C++17. WSJT-X 3.3.0-beta11's JTTY files are C++17 and are taken as they are (JttyDecoder.hpp, JttyReceiveHistory.hpp,
# JttyReceiveLine.hpp, widgets/JttyMessages.hpp, lib/jtty/JttyTransmit.*, lib/jtty/JttyUnicode.cpp - at WSJT-X's own
# paths, held by test/jtty_verbatim.sh); this program's two files around them (jttyreceiver.cpp, the receiver's
# thread; jttylines.cpp, its lines in the two windows) read them and are built the same way. Everything else of the
# program stays gnu++11 and sees JTTY through jttyreceiver.h, jttylines.h and WSJT-X's JttyReceiveAudio.hpp alone,
# which are valid in both (test/jtty_wiring.sh compiles each as gnu++11). The option stands behind the standard
# the whole build is given, and the last one named is the one the compiler takes.
set (wsjt_jtty_CXXSRCS
  jttyreceiver.cpp
  jttylines.cpp
  lib/jtty/JttyTransmit.cpp
  lib/jtty/JttyUnicode.cpp
  jttytransmit.cpp
  Audio/TxAudioQueue.cpp
  Modulator/JttyPcmFifo.cpp
  widgets/JttyMacroSets.cpp
  widgets/JttyKeyRouter.cpp
  widgets/JttyMacroEditor.cpp
  jttymacros.cpp
  )
add_library (wsjt_jtty STATIC ${wsjt_jtty_CXXSRCS})
if (APPLE)
  target_compile_options (wsjt_jtty PRIVATE -std=c++17)
else (APPLE)
  target_compile_options (wsjt_jtty PRIVATE -std=gnu++17)
endif (APPLE)
target_link_libraries (wsjt_jtty Qt5::Widgets)

add_executable (ft4sim lib/ft4/ft4sim.f90 jtdx.rc)
target_link_libraries (ft4sim wsjt_fort wsjt_cxx)
target_include_directories (ft4sim PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)   # CE3TSK

add_executable (ft2sim lib/ft2/ft2sim.f90 jtdx.rc)   # CE3TSK: FT2 is FT4's frame at twice the rate
target_link_libraries (ft2sim wsjt_fort wsjt_cxx)
target_include_directories (ft2sim PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)   # CE3TSK

# CE3TSK 2026-11-17 (MSK144_PLAN.md step 0): WSJT-X 3.0.2's two MSK144 tools. msk144sim writes periods of simulated
# pings (message, T/R period, frequency, ping width, SNR, number of files); msk144code shows how a message is packed
add_executable (msk144sim lib/msk144/msk144sim.f90 jtdx.rc)
target_link_libraries (msk144sim wsjt_fort wsjt_cxx)
target_include_directories (msk144sim PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)

add_executable (msk144code lib/msk144/msk144code.f90 jtdx.rc)
target_link_libraries (msk144code wsjt_fort wsjt_cxx)
target_include_directories (msk144code PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)

# CE3TSK 2026-12-01 (Q65_PLAN.md step 0): WSJT-X 3.3.0-beta11's two Q65 tools. q65sim writes periods of a simulated
# Q65 signal (message, sub-mode, frequency, Doppler spread, DT, drift, T/R period, number of files, SNR);
# q65code shows a message's symbols and tones
add_executable (q65sim lib/q65/q65sim.f90 jtdx.rc)
target_link_libraries (q65sim wsjt_fort wsjt_cxx)
target_include_directories (q65sim PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)

add_executable (q65code lib/q65/q65code.f90 jtdx.rc)
target_link_libraries (q65code wsjt_fort wsjt_cxx)
target_include_directories (q65code PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)

# CE3TSK 2026-12-07 (JTTY_PLAN.md step 0): JTTY's four tools, none installed. WSJT-X 3.3.0-beta11's three, as they
# are: sjtty writes recordings of a simulated transmission (message, frequency, DT, Doppler spread or an ITU
# channel, delay, samples a symbol, number of files, SNR) or, given a message alone, says how it is packed;
# sjtty_qrm writes a band full of signals; rjtty reads recordings through the receiver's inner entry, frame by frame.
# And jttyrx, this program's: recordings through the receiver as WSJT-X's window feeds it from a file, and as the
# running program's receiver will be fed (step 1) - the instrument of test/decode/jttyequal.sh
add_executable (sjtty lib/jtty/sjtty.f90 jtdx.rc)
target_link_libraries (sjtty wsjt_fort wsjt_cxx)
target_include_directories (sjtty PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)

add_executable (sjtty_qrm lib/jtty/sjtty_qrm.f90 jtdx.rc)
target_link_libraries (sjtty_qrm wsjt_fort wsjt_cxx)
target_include_directories (sjtty_qrm PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)

add_executable (rjtty lib/jtty/rjtty.f90 jtdx.rc)
target_link_libraries (rjtty wsjt_fort wsjt_cxx)
target_include_directories (rjtty PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)

add_executable (jttyrx lib/jtty/jttyrx.f90 jtdx.rc)
target_link_libraries (jttyrx wsjt_fort wsjt_cxx)
target_include_directories (jttyrx PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)

# CE3TSK: SuperFox test tools (SUPERFOX_PLAN.md). sfoxsim writes SuperFox audio, sfrx decodes
# wav files through sfrx_sub, which hands them to the same sfrx_core the decoder process calls
# (the process hands it the band as reals since 2026-10-12; for a 16-bit file the numbers are the same).
add_executable (sfoxsim lib/superfox/sfoxsim.f90 jtdx.rc)
target_link_libraries (sfoxsim wsjt_fort wsjt_cxx)
target_include_directories (sfoxsim PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)

add_executable (sfrx lib/superfox/sfrx.f90 jtdx.rc)
target_link_libraries (sfrx wsjt_fort wsjt_cxx)
target_include_directories (sfrx PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)
if (WIN32)
  # CE3TSK: the Fortran is compiled with OpenMP, so local arrays are on the stack: the SuperFox
  # receiver's chain peaks near 5 MB (sfox_remove_tone alone holds 2.9 MB), against MinGW's 2 MB
  # default. jtdxjt9 gets its 16 MB further down; these two tools need it for the same reason.
  # Not run here - there is no Windows toolchain on the machine this was written on.
  set_target_properties (sfrx sfoxsim PROPERTIES LINK_FLAGS -Wl,--stack,16777216)
endif ()

add_executable (ft8sim lib/ft8sim.f90 jtdx.rc)
target_link_libraries (ft8sim wsjt_fort wsjt_cxx)
target_include_directories (ft8sim PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)   # CE3TSK

add_executable (ft8sim_gfsk lib/ft8sim_gfsk.f90 jtdx.rc)
target_link_libraries (ft8sim_gfsk wsjt_fort wsjt_cxx)
target_include_directories (ft8sim_gfsk PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)   # CE3TSK

add_executable (jt65sim lib/jt65sim.f90 jtdx.rc)
target_link_libraries (jt65sim wsjt_fort wsjt_cxx)
target_include_directories (jt65sim PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)   # CE3TSK

add_executable (jt9sim lib/jt9sim.f90 jtdx.rc)
target_link_libraries (jt9sim wsjt_fort wsjt_cxx)
target_include_directories (jt9sim PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)   # CE3TSK

add_executable (jt10sim lib/jt10sim.f90 jtdx.rc)
target_link_libraries (jt10sim wsjt_fort wsjt_cxx)
target_include_directories (jt10sim PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)   # CE3TSK

add_executable (jt65code lib/jt65code.f90 jtdx.rc)
target_link_libraries (jt65code wsjt_fort wsjt_cxx)
target_include_directories (jt65code PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)   # CE3TSK

add_executable (jt9code lib/jt9code.f90 jtdx.rc)
target_link_libraries (jt9code wsjt_fort wsjt_cxx)
target_include_directories (jt9code PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)   # CE3TSK

generate_version_info (wsprd_VERSION_RESOURCES
  NAME wsprd_jtdx
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  FILE_DESCRIPTION "WSPR mode decoder"
  )
add_executable (wsprd_jtdx ${wsprd_CSRCS} lib/indexx.f90 lib/wsprd/osdwspr.f90 ${wsprd_VERSION_RESOURCES})

target_include_directories (wsprd_jtdx PRIVATE ${FFTW3_INCLUDE_DIRS})
target_link_libraries (wsprd_jtdx ${FFTW3_LIBRARIES})

add_executable (wsprsim ${wsprsim_CSRCS})

# build the jt9 slow mode decoder driver
generate_version_info (jtdxjt9_VERSION_RESOURCES
  NAME jtdxjt9
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  FILE_DESCRIPTION "jtdxjt9 - JTDX slow mode decoder"
  )

add_executable (jtdxjt9 lib/jt9.f90 lib/jt9a.f90 ${PROJECT_BINARY_DIR}/jtdx_iface.f90 ${jt9_CXXSRCS} jtdx.rc ${jtdjt9_VERSION_RESOURCES})
if (${OPENMP_FOUND} OR APPLE)
  if (APPLE)
    # On  Mac  we don't  have  working  OpenMP  support in  the  C/C++
    # compilers so we  have to manually set the  correct linking flags
    # and libraries to get OpenMP support in jt9.
    set_target_properties (jtdxjt9
      PROPERTIES
      Fortran_MODULE_DIRECTORY ${CMAKE_BINARY_DIR}/fortran_modules_omp
      LINK_LIBRARIES "gomp;gcc_s.1" # assume GNU libgcc OpenMP
      )
    wsjt_fortran_openmp (jtdxjt9)
  else (APPLE)
     if (OpenMP_C_FLAGS)
       set_target_properties (jtdxjt9
         PROPERTIES
         COMPILE_FLAGS "${OpenMP_C_FLAGS}"
         LINK_FLAGS "${OpenMP_C_FLAGS}"
         )
     endif (OpenMP_C_FLAGS)
     set_target_properties (jtdxjt9
	PROPERTIES
        Fortran_MODULE_DIRECTORY ${CMAKE_BINARY_DIR}/fortran_modules_omp
        )
  endif (APPLE)
  if (WIN32)
     set_target_properties (jtdxjt9
       PROPERTIES
##       COMPILE_FLAGS "${OpenMP_C_FLAGS}"
##       LINK_FLAGS "${OpenMP_C_FLAGS}"
#       LINK_FLAGS -Wl,--stack,8388608
       LINK_FLAGS -Wl,--stack,16777216
##       Fortran_MODULE_DIRECTORY ${CMAKE_BINARY_DIR}/fortran_modules_omp
      )
  endif ()
  target_link_libraries (jtdxjt9 wsjt_fort_omp wsjt_cxx Qt5::Core)
else (${OPENMP_FOUND} OR APPLE)
  target_link_libraries (jtdxjt9 wsjt_fort wsjt_cxx Qt5::Core)
  target_include_directories (jtdxjt9 PRIVATE ${CMAKE_BINARY_DIR}/fortran_modules)   # CE3TSK
endif (${OPENMP_FOUND} OR APPLE)

# CE3TSK 2026-09-25: fail the build when a Fortran module exports a variable that looks like a
# leaked loop counter - the index of an implied-DO in a module initialiser, which every implicitly
# typed user of the module then shares across the decoder threads (packjt77's i, rc02 to rc08: the
# FT4 decoder crashed). See CMake/check_module_globals.cmake. It reads the library the decoder
# links, and jtdxjt9 waits for it, so a failing check stops the decoder from being built. The
# stamp is written only when the check passes, so a failed check runs again on the next build.
if (CMAKE_NM)
  # CE3TSK 2026-09-25: BOTH Fortran libraries, not just the one jtdxjt9 links. wsjt_fort is what
  # jtdx itself, every simulator and every test/fortran unit link, and it kept the leaked symbols
  # for four days after the fix because only wsjt_fort_omp was being checked (test/module_checks.sh
  # found it).
  set (module_check_libs wsjt_fort)
  if (TARGET wsjt_fort_omp)
    list (APPEND module_check_libs wsjt_fort_omp)
  endif ()
  set (module_check_stamps)
  foreach (module_check_lib IN LISTS module_check_libs)
    set (module_check_stamp ${CMAKE_BINARY_DIR}/module_globals_${module_check_lib}.stamp)
    add_custom_command (OUTPUT ${module_check_stamp}
      COMMAND ${CMAKE_COMMAND} -DNM=${CMAKE_NM} -DLIB=$<TARGET_FILE:${module_check_lib}>
              -DSTAMP=${module_check_stamp} -P ${PROJECT_SOURCE_DIR}/CMake/check_module_globals.cmake
      DEPENDS ${module_check_lib} ${PROJECT_SOURCE_DIR}/CMake/check_module_globals.cmake
      COMMENT "Checking ${module_check_lib} for leaked Fortran loop variables"
      VERBATIM)
    list (APPEND module_check_stamps ${module_check_stamp})
  endforeach ()
  add_custom_target (check_module_globals ALL DEPENDS ${module_check_stamps})
  add_dependencies (jtdxjt9 check_module_globals)
else ()
  message (WARNING "No nm (CMAKE_NM): the check for leaked Fortran loop variables is skipped")
endif ()

# CE3TSK 2026-09-25: and the same thing at the source level, which catches what nm cannot - an
# index whose name is longer than two characters, a module whose symbol an ONLY list elsewhere
# hides, and the DATA form - and needs no toolchain support, so it runs even where CMAKE_NM is
# empty. See CMake/check_module_implied_do.cmake for the measured table of what each check sees.
set (implied_do_stamp ${CMAKE_BINARY_DIR}/module_implied_do.stamp)
file (GLOB_RECURSE implied_do_sources ${PROJECT_SOURCE_DIR}/lib/*.f90 ${PROJECT_SOURCE_DIR}/lib/*.F90
                                       ${PROJECT_SOURCE_DIR}/lib/*.f ${PROJECT_SOURCE_DIR}/lib/*.for)
add_custom_command (OUTPUT ${implied_do_stamp}
  COMMAND ${CMAKE_COMMAND} -DSRCDIR=${PROJECT_SOURCE_DIR}/lib -DSTAMP=${implied_do_stamp}
          -P ${PROJECT_SOURCE_DIR}/CMake/check_module_implied_do.cmake
  DEPENDS ${implied_do_sources} ${PROJECT_SOURCE_DIR}/CMake/check_module_implied_do.cmake
  COMMENT "Checking lib for implied-DO in module-scope initialisers"
  VERBATIM)
add_custom_target (check_module_implied_do ALL DEPENDS ${implied_do_stamp})
add_dependencies (jtdxjt9 check_module_implied_do)

# build the main application
generate_version_info (jtdx_VERSION_RESOURCES
  NAME jtdx
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  )

add_executable (jtdx MACOSX_BUNDLE
  ${wsjtx_CXXSRCS}
  ${wsjtx_GENUISRCS}
  jtdx.rc
  ${WSJTX_ICON_FILE}
  ${wsjtx_RESOURCES_RCC}
  ${jtdx_VERSION_RESOURCES}
  )
# CE3TSK 2026-09-25: jtdx links wsjt_fort, so it waits for the leaked-loop-variable check too
if (TARGET check_module_globals)
  add_dependencies (jtdx check_module_globals)
endif ()
add_dependencies (jtdx check_module_implied_do)

if (WSJT_CREATE_WINMAIN)
  set_target_properties (jtdx PROPERTIES WIN32_EXECUTABLE ON)
endif (WSJT_CREATE_WINMAIN)

set_target_properties (jtdx PROPERTIES
  MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Darwin/Info.plist.in"
  MACOSX_BUNDLE_INFO_STRING "${WSJTX_DESCRIPTION_SUMMARY}"
  MACOSX_BUNDLE_ICON_FILE "${WSJTX_ICON_FILE}"
  MACOSX_BUNDLE_BUNDLE_VERSION ${wsjtx_VERSION}
  MACOSX_BUNDLE_SHORT_VERSION_STRING "v${wsjtx_VERSION}"
  MACOSX_BUNDLE_LONG_VERSION_STRING "Version ${wsjtx_VERSION}"
  MACOSX_BUNDLE_BUNDLE_NAME "JTDX_contest"                 # CE3TSK: was ${PROJECT_NAME} = JTDX
  MACOSX_BUNDLE_BUNDLE_EXECUTABLE_NAME "JTDX_contest"       # CE3TSK: must match OUTPUT_NAME below
  MACOSX_BUNDLE_COPYRIGHT "${PROJECT_COPYRIGHT}"
  # CE3TSK: LaunchServices keys on CFBundleIdentifier - sharing tech.jtdx with a stock install
  # makes the two fight over file associations, "Open With" and the icon cache.
  MACOSX_BUNDLE_GUI_IDENTIFIER "tech.jtdx.contest"
  )

# CE3TSK: the .app directory takes its name from the target's output name, so it has to move in
# lockstep with CMAKE_INSTALL_BINDIR above - otherwise the helper binaries install into
# JTDX_contest.app/Contents/MacOS while the bundle itself is still jtdx.app.
if (APPLE)
  set_target_properties (jtdx PROPERTIES OUTPUT_NAME "${WSJTX_BUNDLE_NAME}")
endif ()

# CE3TSK: main.cpp installs the shared memory launch daemon when the macOS limits are too small.
# Its text is compiled in from Darwin/com.jtdx.sysctl.plist (jtdx_sysctl_plist.h) - not read from
# the bundle at run time, where anything running as the user could change what then runs as root.
if (APPLE)
  file (READ "${CMAKE_CURRENT_SOURCE_DIR}/Darwin/com.jtdx.sysctl.plist" JTDX_SYSCTL_PLIST)
  set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS Darwin/com.jtdx.sysctl.plist)
  configure_file (Darwin/jtdx_sysctl_plist.h.in "${CMAKE_CURRENT_BINARY_DIR}/jtdx_sysctl_plist.h" @ONLY)
endif ()

target_include_directories (jtdx PRIVATE ${FFTW3_INCLUDE_DIRS})
if (WIN32)
  target_link_libraries (jtdx winhttp)   # CE3TSK: WinHttpFetch, FileDownload's Windows transport
endif ()
target_link_libraries (jtdx jtdx_zlib)   # CE3TSK 2026-11-24 (TODO.md 3.-283, stage 4): the users file's ZIP - every system
if (APPLE)
  target_link_libraries (jtdx Qt5::SerialPort wsjt_jtty wsjt_fort wsjt_cxx wsjt_qt wsjt_qtmm ${FFTW3_LIBRARIES})
else (APPLE)
  target_link_libraries (jtdx Qt5::SerialPort wsjt_jtty wsjt_fort_omp wsjt_cxx wsjt_qt wsjt_qtmm ${FFTW3_LIBRARIES})
  if (OpenMP_C_FLAGS)
    set_target_properties (jtdx PROPERTIES
      COMPILE_FLAGS "${OpenMP_C_FLAGS}"
      LINK_FLAGS "${OpenMP_C_FLAGS}"
      )
  endif (OpenMP_C_FLAGS)
  set_target_properties (jtdx PROPERTIES
    Fortran_MODULE_DIRECTORY ${CMAKE_BINARY_DIR}/fortran_modules_omp
    )
  if (WIN32)
    set_target_properties (jtdx PROPERTIES
      LINK_FLAGS -Wl,--stack,16777216
      )
  endif ()
endif ()

add_resources (message_aggregator_RESOURCES /qss ${message_aggregator_STYLESHEETS})
configure_file (message_aggregator.qrc.in message_aggregator.qrc @ONLY)
qt5_add_resources (message_aggregator_RESOURCES_RCC 
  ${CMAKE_BINARY_DIR}/message_aggregator.qrc
  contrib/QDarkStyleSheet/qdarkstyle/dark/darkstyle.qrc
)
add_executable (message_aggregator
  ${message_aggregator_CXXSRCS}
  jtdx.rc
  ${message_aggregator_RESOURCES_RCC}
  )
target_link_libraries (message_aggregator wsjt_qt Qt5::Widgets)

generate_version_info (udp_daemon_jtdx_VERSION_RESOURCES
  NAME udp_daemon_jtdx
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  FILE_DESCRIPTION "Example WSJT-X UDP Message Protocol daemon"
  )

add_executable (udp_daemon_jtdx
  ${UDPDaemon_CXXSRCS}
  jtdx.rc
  ${udp_daemon_jtdx_VERSION_RESOURCES}
  )
target_link_libraries (udp_daemon_jtdx Qt5::Core Qt5::Network)

if (WSJT_CREATE_WINMAIN)
  set_target_properties (message_aggregator PROPERTIES WIN32_EXECUTABLE ON)
endif (WSJT_CREATE_WINMAIN)

if (UNIX)
  if (NOT WSJT_SKIP_MANPAGES)
    add_subdirectory (manpages)
    add_dependencies (jtdx manpages)
  endif (NOT WSJT_SKIP_MANPAGES)
  if (NOT APPLE)
    add_subdirectory (debian)
    add_dependencies (jtdx debian)
  endif (NOT APPLE)
endif (UNIX)

#
# installation
#
install (TARGETS jtdx
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT runtime
  BUNDLE DESTINATION . COMPONENT runtime
  )

#install (TARGETS jtdxjt9 jt65code jt9code wsprd message_aggregator udp_daemon
install (TARGETS jtdxjt9 wsprd_jtdx udp_daemon_jtdx
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT runtime
  BUNDLE DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT runtime
  )

install (PROGRAMS
  ${RIGCTL_EXE}
  DESTINATION ${CMAKE_INSTALL_BINDIR}
  #COMPONENT runtime
  RENAME rigctl-jtdx${CMAKE_EXECUTABLE_SUFFIX}
  )

install (PROGRAMS
  ${RIGCTLD_EXE}
  DESTINATION ${CMAKE_INSTALL_BINDIR}
  #COMPONENT runtime
  RENAME rigctld-jtdx${CMAKE_EXECUTABLE_SUFFIX}
  )

install (PROGRAMS
  ${RIGCTLCOM_EXE}
  DESTINATION ${CMAKE_INSTALL_BINDIR}
  #COMPONENT runtime
  RENAME rigctlcom-jtdx${CMAKE_EXECUTABLE_SUFFIX}
  )

install (FILES
  COPYING
  AUTHORS
  THANKS
  NEWS
  INSTALL
  BUGS
  DESTINATION ${CMAKE_INSTALL_DOCDIR}
  #COMPONENT runtime
  )

install (FILES
  cty.dat
  cty.dat_copyright.txt
  contrib/Ephemeris/JPLEPH
  contrib/CallDB/ALLCALL7.TXT
  contrib/CallDB/CALL3.TXT
  DESTINATION ${CMAKE_INSTALL_DATADIR}/${CMAKE_PROJECT_NAME}
  #COMPONENT runtime
  )

#
# Mac installer files
#
if (APPLE)
    install (FILES
        Darwin/ReadMe.txt
        Darwin/com.jtdx.sysctl.plist
        DESTINATION .
        #COMPONENT runtime
    )
endif (APPLE)


#
# uninstall support
#
configure_file (
  "${CMAKE_CURRENT_SOURCE_DIR}/CMake/cmake_uninstall.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
  @ONLY)
add_custom_target (uninstall
  "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake")


# creates svnversion.h using cmake script
add_custom_target (revisiontag
  COMMAND ${CMAKE_COMMAND} -D SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR} -D OUTPUT_DIR=${PROJECT_BINARY_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/getsvn.cmake
  COMMENT "Generating Subversion revision information"
  VERBATIM
  )
# explicitly say that the wsjt_qt depends on custom target, this is
# done indirectly so that the revisiontag target gets built exactly
# once per build
add_dependencies(wsjt_qt revisiontag)


# CE3TSK 2026-09-25: the GUI/decoder interface fingerprint, compiled into both halves so that a
# mismatched pair - a stale jtdxjt9 from an older build, or stock JTDX's / WSJT-X's decoder found
# first - is reported at start-up instead of decoding rubbish. See CMake/InterfaceFingerprint.cmake
# and the check in mainwindow.cpp; the decoder prints its own identity with `jtdxjt9 -v`.
include (${PROJECT_SOURCE_DIR}/CMake/InterfaceFingerprint.cmake)
jtdx_interface_fingerprint (JTDX_IFACE_HASH
  "${PROJECT_SOURCE_DIR}/commons.h" "${PROJECT_SOURCE_DIR}/lib/jt9com.f90"
  "${PROJECT_SOURCE_DIR}/lib/constants.f90")
# ... and cmake must run again when any of them changes, or an incremental build keeps the old
# hash and a pair that no longer agrees passes the check (review 2026-09-25)
set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  commons.h lib/jt9com.f90 lib/constants.f90)
message (STATUS "Shared-memory interface fingerprint: ${JTDX_IFACE_HASH}")
configure_file (
  "${PROJECT_SOURCE_DIR}/lib/jtdx_iface.f90.in"
  "${PROJECT_BINARY_DIR}/jtdx_iface.f90"
  @ONLY)

#
# versioning and configuration
#

# CE3TSK 2026-09-28: wsjtx_config.h passes the Fortran hidden string lengths as size_t, which is
# gfortran 8 and later; any other Fortran compiler stops here. It used to test the C++ compiler's
# __GNUC__, 4 under Apple clang, so every macOS build passed int (Luigi IW5DNZ).
# See CMake/FortranCharlen.cmake.
include (${PROJECT_SOURCE_DIR}/CMake/FortranCharlen.cmake)
jtdx_require_fortran_charlen ("${CMAKE_Fortran_COMPILER_ID}" "${CMAKE_Fortran_COMPILER_VERSION}")

configure_file (
  "${PROJECT_SOURCE_DIR}/wsjtx_config.h.in"
  "${PROJECT_BINARY_DIR}/wsjtx_config.h"
  )
include_directories (BEFORE "${PROJECT_BINARY_DIR}")


if (NOT WIN32 AND NOT APPLE)
  # install a desktop file so wsjtx appears in the application start
  # menu with an icon
  install (
    FILES jtdx_contest.desktop
    DESTINATION share/applications
    #COMPONENT runtime
    )
  install (
    FILES icons/Unix/jtdx_contest_icon.png
    DESTINATION share/pixmaps
    #COMPONENT runtime
    )
endif (NOT WIN32 AND NOT APPLE)


#
# bundle fixup only done in Release or MinSizeRel configurations
#
if (NOT is_debug_build)

  get_target_property (QtCore_location Qt5::Core LOCATION)
  get_filename_component (QtCore_location ${QtCore_location} PATH)
  list (APPEND fixup_library_dirs ${QtCore_location})

  if (APPLE)
    set (CMAKE_POSTFLIGHT_SCRIPT
      "${jtdx_BINARY_DIR}/postflight.sh")
    set (CMAKE_POSTUPGRADE_SCRIPT
      "${jtdx_BINARY_DIR}/postupgrade.sh")
    configure_file ("${jtdx_SOURCE_DIR}/Darwin/postflight.sh.in"
      "${CMAKE_POSTFLIGHT_SCRIPT}")
    configure_file ("${jtdx_SOURCE_DIR}/Darwin/postupgrade.sh.in"
      "${CMAKE_POSTUPGRADE_SCRIPT}")
  endif ()

  if (APPLE OR WIN32)
    # install rules for including 3rd party libs such as Qt

    # install a qt.conf file
    install (CODE "
        get_filename_component (the_qt_conf \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${WSJT_QT_CONF_DESTINATION}/qt.conf\" REALPATH)
        file (WRITE \"\${the_qt_conf}\"
\"[Paths]
\")
"
      #COMPONENT runtime
      )

    # if a system Qt is used (e.g. installed in /usr/lib/), it will not be included in the installation
    if (APPLE)
      # CE3TSK: the bundle executable is jtdx's OUTPUT_NAME, JTDX_contest, not jtdx
      get_target_property (fixup_exe_name jtdx OUTPUT_NAME)
      set (fixup_exe "\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/${fixup_exe_name}")
    else ()
      set (fixup_exe "\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/${CMAKE_PROJECT_NAME}${CMAKE_EXECUTABLE_SUFFIX}")
    endif ()

    #get_filename_component (hamlib_lib_dir ${hamlib_LIBRARIES} PATH)

    if (APPLE)
      # install required Qt plugins
      install (
	DIRECTORY
	${QT_PLUGINS_DIR}/platforms
	${QT_PLUGINS_DIR}/audio
	${QT_PLUGINS_DIR}/accessible
	${QT_PLUGINS_DIR}/imageformats
	DESTINATION ${WSJT_PLUGIN_DESTINATION}
	CONFIGURATIONS Release MinSizeRel
	#COMPONENT runtime
	FILES_MATCHING PATTERN "*${CMAKE_SHARED_LIBRARY_SUFFIX}"
	PATTERN "*minimal*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
	PATTERN "*offscreen*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
	PATTERN "*quick*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
	PATTERN "*_debug${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
	)
      # install (
      # 	DIRECTORY
      # 	${QT_PLUGINS_DIR}/platforms
      # 	${QT_PLUGINS_DIR}/audio
      #         ${QT_PLUGINS_DIR}/accessible
      # 	DESTINATION ${WSJT_PLUGIN_DESTINATION}
      # 	CONFIGURATIONS Debug
      # 	#COMPONENT runtime
      # 	FILES_MATCHING PATTERN "*_debug${CMAKE_SHARED_LIBRARY_SUFFIX}"
      # 	PATTERN "*minimal*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
      # 	PATTERN "*offscreen*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
      # 	PATTERN "*quick*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
      # 	)

      # add plugins path for Mac Bundle
      install (CODE "
          get_filename_component (the_qt_conf \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${WSJT_QT_CONF_DESTINATION}/qt.conf\" REALPATH)
          file (APPEND \"\${the_qt_conf}\"
\"Plugins = PlugIns
\")
"
	#COMPONENT runtime
	)
    endif (APPLE)

    if (WIN32)
      # DLL directory
      #set (hamlib_lib_dir ${hamlib_lib_dir}/../bin)

      get_filename_component (fftw_lib_dir ${FFTW3F_LIBRARY} PATH)
      list (APPEND fixup_library_dirs ${fftw_lib_dir})

      # install required Qt plugins
      install (
	DIRECTORY
	${QT_PLUGINS_DIR}/platforms
	${QT_PLUGINS_DIR}/accessible
	${QT_PLUGINS_DIR}/audio
	${QT_PLUGINS_DIR}/imageformats
	DESTINATION ${WSJT_PLUGIN_DESTINATION}
	CONFIGURATIONS Release MinSizeRel
	#COMPONENT runtime
	FILES_MATCHING PATTERN "*${CMAKE_SHARED_LIBRARY_SUFFIX}"
	PATTERN "*minimal*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
	PATTERN "*offscreen*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
	PATTERN "*quick*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
	PATTERN "*d${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
	)
      # install (
      # 	DIRECTORY
      # 	${QT_PLUGINS_DIR}/platforms
      # 	${QT_PLUGINS_DIR}/accessible
      # 	${QT_PLUGINS_DIR}/audio
      # 	DESTINATION ${WSJT_PLUGIN_DESTINATION}
      # 	CONFIGURATIONS Debug
      # 	#COMPONENT runtime
      # 	FILES_MATCHING PATTERN "*d${CMAKE_SHARED_LIBRARY_SUFFIX}"
      # 	PATTERN "*minimal*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
      # 	PATTERN "*offscreen*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
      # 	PATTERN "*quick*${CMAKE_SHARED_LIBRARY_SUFFIX}" EXCLUDE
      # 	)

      # add plugins path for WIN32
      file (RELATIVE_PATH _plugins_path "${CMAKE_INSTALL_PREFIX}/${WSJT_QT_CONF_DESTINATION}" "${CMAKE_INSTALL_PREFIX}/${WSJT_PLUGIN_DESTINATION}")
      install (CODE "
        get_filename_component (the_qt_conf \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${WSJT_QT_CONF_DESTINATION}/qt.conf\" REALPATH)
        file (APPEND \"\${the_qt_conf}\"
\"Plugins = ${_plugins_path}
\")
"
	#COMPONENT runtime
	)

      set (gp_tool "objdump")	# we want MinGW tool - not MSVC (See GetPrerequisites.cmake)
    endif (WIN32)

    #list (APPEND fixup_library_dirs ${hamlib_lib_dir})
    #list (APPEND fixup_library_dirs ${hamlib_LIBRARY_DIRS})

    install (CODE "
        get_filename_component (the_path \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${WSJT_PLUGIN_DESTINATION}\" REALPATH)
        file (GLOB_RECURSE QTPLUGINS \"\${the_path}/*${CMAKE_SHARED_LIBRARY_SUFFIX}\")
        set (CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/CMake/Modules ${CMAKE_MODULE_PATH})
        include (BundleUtilities)
        set (BU_CHMOD_BUNDLE_ITEMS ON)
        set (gp_tool ${gp_tool})
        # canonicalize path in install context
        get_filename_component (the_exe ${fixup_exe} REALPATH)
        fixup_bundle (\"\${the_exe}\" \"\${QTPLUGINS}\" \"${fixup_library_dirs}\")"
      #COMPONENT runtime
      )
  endif (APPLE OR WIN32)

endif (NOT is_debug_build)


#
# packaging
#
set (CPACK_PACKAGE_DESCRIPTION_FILE "${CMAKE_SOURCE_DIR}/package_description.txt")
set (CPACK_MONOLITHIC_INSTALL 1)
set (CPACK_PACKAGE_NAME "${CMAKE_PROJECT_NAME}")
#set (CPACK_PACKAGE_NAME JTDX)
set (CPACK_PACKAGE_VERSION_MAJOR ${WSJTX_VERSION_MAJOR})
set (CPACK_PACKAGE_VERSION_MINOR ${WSJTX_VERSION_MINOR})
set (CPACK_PACKAGE_VERSION_PATCH ${WSJTX_VERSION_PATCH})
if (WIN32)
  set (CPACK_GENERATOR "NSIS")
elseif (APPLE)
  set (CPACK_GENERATOR "DragNDrop")
  set (CPACK_SYSTEM_NAME ${CMAKE_SYSTEM_NAME}-${PROJECT_ARCHITECTURE})
else ()
  find_program (DPKG_BUILDER dpkg-buildpackage DOC "Debian package builder")
  if (DPKG_BUILDER)
    #
    # Derive the correct filename for a Debian package because the DEB
    # generator doesn't do this correctly at present.
    #
#    STRING(REPLACE "_" "-" CPACK_PACKAGE_VERSION_PATCH ${WSJTX_VERSION_PATCH})
    find_program (DPKG_PROGRAM dpkg DOC "dpkg program of Debian-based systems")
    if (DPKG_PROGRAM)
      execute_process (
	COMMAND ${DPKG_PROGRAM} --print-architecture
	OUTPUT_VARIABLE CPACK_DEBIAN_PACKAGE_ARCHITECTURE
	OUTPUT_STRIP_TRAILING_WHITESPACE
	)
    else (DPKG_PROGRAM)
      set (CPACK_DEBIAN_PACKAGE_ARCHITECTURE noarch)
    endif (DPKG_PROGRAM)

    list (APPEND CPACK_GENERATOR "DEB")
  endif (DPKG_BUILDER)

  find_program (RPMBUILDER rpmbuild DOC "RPM package builder")
  if (RPMBUILDER)
    list (APPEND CPACK_GENERATOR "RPM")
  endif (RPMBUILDER)
endif ()

set (CPACK_DEBIAN_PACKAGE_DESCRIPTION "${PROJECT_DESCRIPTION}")
set (CPACK_DEBIAN_PACKAGE_HOMEPAGE "${PROJECT_HOMEPAGE}")
# CE3TSK: "hamlib (>=4.5~git.20211220)" used to be in this list and made the .deb impossible to
# install - there is no Debian package of that name (apt-cache show hamlib: "No packages found"),
# and unlike the libgfortran entry it had no alternatives to fall back on. It is not needed:
# CPACK_DEBIAN_PACKAGE_SHLIBDEPS below reads what the binaries actually link and contributes the
# real package with a tight bound - libhamlib4t64 (>= 4.5.3) on Ubuntu 24.04 - so hamlib stays
# properly required without a hand-maintained name that goes stale. The rest of this list is
# equally redundant next to shlibdeps but harmless, and its libgfortran alternatives deliberately
# reach back to older distributions.
set (CPACK_DEBIAN_PACKAGE_DEPENDS "libgfortran5 (>=8.3) | libgfortran4 (>=7.3) | libgfortran3 (>=6.3), libfftw3-single3 (>=3.3), libgomp1 (>=6), libqt5serialport5 (>=5.7), libqt5multimedia5-plugins (>=5.7), libqt5widgets5 (>=5.7), libqt5network5 (>=5.7), libqt5printsupport5 (>=5.7), libqt5websockets5 (>=5.7), libusb-1.0-0 (>=1.0.21)")
set (CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)

set (CPACK_RPM_PACKAGE_ARCHITECTURE ${CMAKE_SYSTEM_PROCESSOR})
set (CPACK_RPM_PACKAGE_REQUIRES "qt5-qtbase >= 5.9, qt5-qtserialport >= 5.9, qt5-qtmultimedia >= 5.9, qt5-qtwebsockets >= 5.9, qt5-qtsvg >= 5.9, libusbx >= 1.0.22, libgfortran >= 7, libgomp >= 7, fftw-libs-single >= 3.3, hamlib >= 4.5~git-1")
set (CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION /usr/share/pixmaps /usr/share/applications /usr/share/man /usr/share/man1)

configure_file ("${PROJECT_SOURCE_DIR}/CMakeCPackOptions.cmake.in"
  "${PROJECT_BINARY_DIR}/CMakeCPackOptions.cmake" @ONLY)
set (CPACK_PROJECT_CONFIG_FILE "${PROJECT_BINARY_DIR}/CMakeCPackOptions.cmake")

include (CPack)

# CE3TSK: finish the Mac bundle once everything is in it - minimum macOS into Info.plist and the
# DMG's ReadMe, then an ad hoc re-signing (see Darwin/finish_bundle). This has to stay the last
# thing in the file: install rules run either top level first, then each subdirectory in
# add_subdirectory order (policy CMP0082 OLD, today with a 3.7.2 minimum), or all in declaration
# order (CMP0082 NEW) - last is after fixup_bundle and the manpages/doc installs either way.
# Debug builds too: Darwin/ReadMe.txt is installed for every build and needs filling in.
if (APPLE)
  add_subdirectory (Darwin/finish_bundle)
endif ()
