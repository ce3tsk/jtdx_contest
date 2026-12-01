!
! readwav - open and read the header of a WAV format file
!
! On successful exit the file is left positioned at the start of the
! data.
!
! Example of usage:
!
!  use readwav
!  integer*2 sample
!  type(wav_header) wav
!  call wav%read ('file.wav')
!  write (*,*) 'Sample rate is: ', wav%audio_format%sample_rate
!  do i=0,wav%data_size
!    read (unit=wav%lun) sample
!    ! process sample
!  end do
!
! CE3TSK 2026-12-01 (TODO.md 3.-325, the review of Q65's step 0): call wav%read ('file.wav', ios) - with the second
! argument a file that is not there, cannot be read or is no wav file does not end the PROGRAM with gfortran's
! "Fortran runtime error" and a backtrace: ios says what it was, the file is closed again, and the caller refuses
! it in its own words (lib/q65/q65_files.f90). 0 the header is read, the file is open at its samples; 1 the file
! cannot be opened; 2 it does not begin as a wav file does ("RIFF", a length, "WAVE"); 3 it ends before its "fmt "
! and "data" chunks are found, or a chunk says a length below nought. Without the second argument nothing is
! changed - the callers that do not ask are answered as they were.
! Test: test/decode/q65equal.sh row 15
!
module readwav
  implicit none

  type format_chunk
     integer*2 audio_format
     integer*2 num_channels
     integer sample_rate
     integer byte_rate
     integer*2 block_align
     integer*2 bits_per_sample
  end type format_chunk
  
  type, public :: wav_header
     integer :: lun
     type(format_chunk) :: audio_format
     integer :: data_size
   contains
     procedure :: read
  end type wav_header

  private
contains
  subroutine read (this, filename, ios)
    implicit none

    type riff_descriptor
       character(len=4) :: id
       integer :: size
    end type riff_descriptor

    class(wav_header), intent(inout) :: this
    character(len=*), intent(in) :: filename
    integer, intent(out), optional :: ios

    integer :: filepos
    type(riff_descriptor) :: desc
    character(len=4) :: riff_type
    integer :: ierr
    logical :: lfmt

    if (present (ios)) then
       ios = 1
       open (newunit=this%lun, file=filename, access='stream', form='unformatted', status='old', iostat=ierr)
       if (ierr .ne. 0) return
       ios = 2
       read (unit=this%lun, iostat=ierr) desc,riff_type
       if (ierr .ne. 0) go to 900
       if (desc%id .ne. 'RIFF' .or. riff_type .ne. 'WAVE') go to 900
       inquire (unit=this%lun, pos=filepos)
       ios = 3
       lfmt = .false.
       do
          read (unit=this%lun, pos=filepos, iostat=ierr) desc
          if (ierr .ne. 0) go to 900
          inquire (unit=this%lun, pos=filepos)
          if (desc%id .eq. 'fmt ') then
             read (unit=this%lun, iostat=ierr) this%audio_format
             if (ierr .ne. 0) go to 900
             lfmt = .true.
          else if (desc%id .eq. 'data') then
             this%data_size = desc%size
             exit
          end if
          if (desc%size .lt. 0) go to 900
          filepos = filepos + (desc%size + 1) / 2 * 2 ! pad to even alignment
       end do
       if (.not. lfmt) go to 900
       ios = 0
       return
900    close (unit=this%lun)
       return
    end if

    open (newunit=this%lun, file=filename, access='stream', form='unformatted', status='old')
    read (unit=this%lun) desc,riff_type
    inquire (unit=this%lun, pos=filepos)
    do
       read (unit=this%lun, pos=filepos) desc
       inquire (unit=this%lun, pos=filepos)
       if (desc%id .eq. 'fmt ') then
          read (unit=this%lun) this%audio_format
       else if (desc%id .eq. 'data') then
          this%data_size = desc%size
          exit
       end if
       filepos = filepos + (desc%size + 1) / 2 * 2 ! pad to even alignment
    end do
  end subroutine read
end module readwav
