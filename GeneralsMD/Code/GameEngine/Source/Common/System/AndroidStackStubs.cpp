#if defined(__ANDROID__) && !defined(RTS_DEBUG) && !defined(IG_DEBUG_STACKTRACE)
void FillStackAddresses(void** addresses, unsigned int count, unsigned int skip)
{
    (void)addresses;
    (void)count;
    (void)skip;
}

void StackDumpFromAddresses(void** addresses, unsigned int count, void (*callback)(const char*))
{
    (void)addresses;
    (void)count;
    (void)callback;
}
#endif
