---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 13:02:09 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (6 unique values: 60-82 cores)</summary>

```
1796925309 64
1796925314 64
1796925319 64
1796925324 62
1796925329 62
1796925334 62
1796925339 60
1796925344 60
1796925349 60
1796925354 60
1796925359 62
1796925364 62
1796925369 78
1796925374 78
1796925379 78
1796925385 78
1796925390 78
1796925395 82
1796925400 82
1796925405 82
```
</details>

---

