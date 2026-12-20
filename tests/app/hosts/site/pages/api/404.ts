// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

import type { Props } from "@vok/app";

export async function handle(props: Props): Promise<Response> {
    return Response.json({ error: "api missing" }, { status: 404 });
}
