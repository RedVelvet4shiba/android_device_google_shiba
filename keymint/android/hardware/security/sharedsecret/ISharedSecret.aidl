/*
 * Copyright (C) 2020 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * limitations under the License.
 */

package android.hardware.security.sharedsecret;

interface ISharedSecret {
  android.hardware.security.sharedsecret.SharedSecretParameters getSharedSecretParameters();
  byte[] computeSharedSecret(in android.hardware.security.sharedsecret.SharedSecretParameters[] params);
  const String KEY_AGREEMENT_LABEL = "KeymasterSharedMac";
  const String KEY_CHECK_LABEL = "Keymaster HMAC Verification";
}
