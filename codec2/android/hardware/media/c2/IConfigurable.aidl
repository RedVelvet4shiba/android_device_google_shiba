package android.hardware.media.c2;

interface IConfigurable {
    android.hardware.media.c2.IConfigurableConfigResult config(in android.hardware.media.c2.Params inParams, in boolean mayBlock);
    int getId();
    @utf8InCpp String getName();
    android.hardware.media.c2.IConfigurableQueryResult query(in int[] indices, in boolean mayBlock);
    android.hardware.media.c2.ParamDescriptor[] querySupportedParams(in int start, in int count);
    android.hardware.media.c2.IConfigurableQuerySupportedValuesResult querySupportedValues(in android.hardware.media.c2.FieldSupportedValuesQuery[] inFields, in boolean mayBlock);
}
