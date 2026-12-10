---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 12:58:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 33 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 13 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (3 unique values: 33-64 cores)</summary>

```
1796925261 33
1796925266 64
1796925271 64
1796925277 64
1796925282 64
1796925287 64
1796925292 64
1796925297 64
1796925302 64
1796925307 64
1796925312 64
1796925317 64
1796925322 64
1796925327 64
1796925332 64
1796925337 46
1796925342 46
1796925347 46
1796925352 46
1796925357 46
```
</details>

---

