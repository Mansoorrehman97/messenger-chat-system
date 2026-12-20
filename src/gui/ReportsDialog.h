// ReportsDialog.h
#pragma once

#include <iostream>
#include <QDialog>

using namespace std;

namespace mcs {

class MessengerApp;

class ReportsDialog : public QDialog {
    Q_OBJECT
public:
    explicit ReportsDialog(MessengerApp* app, QWidget* parent = nullptr);
};

} // namespace mcs
