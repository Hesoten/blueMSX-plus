// Answers the request that install.js sends each time the page is opened, for Cloudflare Pages. The invocation count is
// the number of page opens. Nothing is stored. _routes.json limits this worker to /count.
// Copyright (C) 2026 Hesoten
// SPDX-License-Identifier: BSD-3-Clause
export default {
  fetch(request, env) {
    const isCount = request.method === 'POST' && new URL(request.url).pathname === '/count';
    return isCount ? new Response(null, { status: 204 }) : env.ASSETS.fetch(request);
  }
};
