---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-01 11:46:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 76 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 10 |
| Allocations | 36 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 72-76 cores)</summary>

```
1796143249 76
1796143254 76
1796143259 76
1796143264 76
1796143269 76
1796143274 76
1796143279 76
1796143284 76
1796143289 74
1796143294 74
1796143299 74
1796143304 74
1796143309 72
1796143314 72
1796143319 72
1796143324 72
1796143329 72
1796143334 72
1796143339 72
1796143344 72
```
</details>

---

