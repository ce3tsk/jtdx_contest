! This source code file was last time modified by Igor UA3DJY on January 18th, 2017.
! All changes are shown in the patch file coming together with the full JTDX source code.

! CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): 300, was 120 - Q65's five-minute period (commons.h holds the same number)
  integer, parameter :: NTMAX=300
  integer, parameter :: NMAX=NTMAX*12000 !Total sample intervals (one minute)
  integer, parameter :: NDMAX=NTMAX*1500 !Sample intervals at 1500 Hz rate
  integer, parameter :: NSMAX=6827       !Max length of saved spectra
  integer, parameter :: MAXFFT3=16384