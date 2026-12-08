#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define LINES 10
#define BUFF_SIZE 1024

#define READ_ERROR 1
#define WRITE_ERROR 2

int write_str(const char *str) {
  return write(STDOUT_FILENO, str, strlen(str));
}

int print_header(const char *name, int first) {
  if (!first && write_str("\n") == -1) {
    return -1;
  }
  if (write_str("==> ") == -1 || write_str(name) == -1 ||
      write_str(" <==\n") == -1) {
    return -1;
  }
  return 0;
}

// prints the last LINES lines of the file
// returns 0, READ_ERROR or WRITE_ERROR (errno is set by the failed call)
int print_last_lines(int fd) {
  char c;

  // read on a directory always fails with EISDIR, but lseek on a directory
  // works differently on different file systems (on tmpfs it gives EINVAL),
  // so first we check if the file can be read at all
  int bytes_read = read(fd, &c, 1);
  if (bytes_read == -1) {
    return READ_ERROR;
  }
  if (bytes_read == 0) {
    return 0; // empty file
  }

  off_t size = lseek(fd, 0, SEEK_END);
  if (size == -1) {
    return READ_ERROR;
  }

  // go back from the end one byte at a time and count the new lines
  off_t start = 0;
  int lines = 0;
  for (off_t pos = size - 1; pos >= 0; pos--) {
    if (lseek(fd, pos, SEEK_SET) == -1) {
      return READ_ERROR;
    }
    if (read(fd, &c, 1) == -1) {
      return READ_ERROR;
    }

    // the '\n' at the very end of the file only ends the last line
    if (c == '\n' && pos != size - 1) {
      lines++;
      if (lines == LINES) {
        start = pos + 1;
        break;
      }
    }
  }

  if (lseek(fd, start, SEEK_SET) == -1) {
    return READ_ERROR;
  }

  char buff[BUFF_SIZE];
  do {
    bytes_read = read(fd, buff, BUFF_SIZE);
    if (bytes_read == -1) {
      return READ_ERROR;
    }
    if (bytes_read > 0 && write(STDOUT_FILENO, buff, bytes_read) == -1) {
      return WRITE_ERROR;
    }
  } while (bytes_read > 0);

  return 0;
}

int main(int argc, char const *argv[]) {
  if (argc <= 1) {
    fprintf(stderr, "%s: invalid number of arguments\n", argv[0]);
    return 1;
  }

  int return_value = 0;
  int first = 1;

  for (int i = 1; i < argc; i++) {
    int fd = open(argv[i], O_RDONLY);
    if (fd == -1) {
      fprintf(stderr, "%s: cannot open '%s' for reading: %s\n", argv[0],
              argv[i], strerror(errno));
      return_value = 1;
      continue;
    }

    if (argc > 2) {
      if (print_header(argv[i], first) == -1) {
        fprintf(stderr, "%s: error writing 'standard output': %s\n", argv[0],
                strerror(errno));
        close(fd);
        return 1;
      }
      first = 0;
    }

    int result = print_last_lines(fd);
    if (result == READ_ERROR) {
      fprintf(stderr, "%s: error reading '%s': %s\n", argv[0], argv[i],
              strerror(errno));
      return_value = 1;
    } else if (result == WRITE_ERROR) {
      // there is no point to continue if we can't write to stdout
      fprintf(stderr, "%s: error writing 'standard output': %s\n", argv[0],
              strerror(errno));
      close(fd);
      return 1;
    }

    if (close(fd) == -1) {
      fprintf(stderr, "%s: error reading '%s': %s\n", argv[0], argv[i],
              strerror(errno));
      return_value = 1;
    }
  }

  return return_value;
}
