package event.app;

public class CGear {
	/**
	 *	Sets the CGear to a skinNum defined by CGearSkin.h:CGearSkinPaths[]
	 */
	static native void SetSkin(int skinNum): 1000;

	/**
	 *	Sets whether the CGear should display a skin or not.
	 */
	static native void SetSkinDisplay(boolean toggle): 1001;
}
