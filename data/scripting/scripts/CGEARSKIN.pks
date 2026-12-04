import system.Sound;
import event.app.CGear;
import event.actors.Actor;
import event.dialogs.ListMenu;
import event.dialogs.Message;
import system.Runtime;
import system.Input;

// Global script IDs at 20900
// Size of file must match GlobalScript.h
public class CGEARSKIN {
    // 20900
    public static void main() {
        Actor.PauseAll();
        Sound.SEPlay(1351);

        Message.Info(0, 2);
        Input.LastKeyWait();

        int listRetCode;
        ListMenu.InitRightAnchor(31, 5, 0, 1, listRetCode);
        ListMenu.AddItem(1, 1, 1); // Disable/turn-off
        ListMenu.AddItem(2, 2, 2); // Firewatch
        ListMenu.AddItem(3, 3, 3); // RDR2 Firewatch
        ListMenu.AddItem(4, 4, 4); // Meme
        ListMenu.AddItem(5, 5, 5); // Rayquaza
        ListMenu.ShowDialog();
        Message.CloseAll();

        if (listRetCode == 1) {
            CGear.SetSkinDisplay(false);
        }
        if (listRetCode > 1 && listRetCode <= 5) {
            CGear.SetSkin(listRetCode - 2);
        }

        Runtime.FinishSubEvents();
        Actor.UnpauseAll();
    }
}
