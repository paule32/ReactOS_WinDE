#ifndef TEST_SHARE122_FATMOCK_H
#define TEST_SHARE122_FATMOCK_H
void mock_init122(void);
void mock_fail_next122(unsigned);
int mock_dir122(const char *);
int mock_mkdir122(const char *);
int mock_binary122(const char *, const void *, unsigned);
int mock_file122(const char *, const char *);
int mock_read122(const char *, char *, unsigned);
int mock_attr122(const char *);
#endif
