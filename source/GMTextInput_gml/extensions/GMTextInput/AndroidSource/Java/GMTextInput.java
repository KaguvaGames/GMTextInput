package ${YYAndroidPackageName};

import com.gamemaker.ExtensionCore.ExtBridge.GMTextInputView;

public final class GMTextInput extends GMTextInputInternal {
    public GMTextInput() { GMTextInputView.start(RunnerActivity.CurrentActivity); }
}
