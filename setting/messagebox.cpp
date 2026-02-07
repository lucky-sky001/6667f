#include "messagebox.h"

MessageBox::MessageBox()
{
    setStyleSheet("QPushButton {"
                            " min-width: 10em;"
                            " min-height: 5em;"
                            "}"
            "QLabel { min-width: 10em;min-height:10em;font:24px;background-color:#f0f0f0;}");
}

