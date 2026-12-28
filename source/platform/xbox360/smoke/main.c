void DbgPrint(const char *format, ...);
void HalReturnToFirmware(unsigned int routine);

int main(void)
{
    DbgPrint("LCEReborn Xbox 360 OXDK smoke title entered\n");
    HalReturnToFirmware(1);
    return 0;
}
