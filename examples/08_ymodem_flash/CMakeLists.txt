sdk_add_example(08_ymodem_flash
    SRCS
        main.c
        ymodem_app.c
    DEVICES
        dev::sst26
        dev::ymodem
)
