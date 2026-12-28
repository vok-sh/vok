// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

import './throw-with-pending-cycle.mjs';
await null;
await null;
console.log('cycle continued');
