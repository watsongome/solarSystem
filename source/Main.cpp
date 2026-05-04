#include "../headers/Application.h"

int main()
{
    Application App;    //CApplication(as shown in COM_324_Assignment.pdf) won't work because we don't have a class named CApplication
    
    App.Initialise(800, 600, "Solar System");
    
    App.Run();
    
    App.ShutDown();

    return 0;
}