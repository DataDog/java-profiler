---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-24 05:54:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 38 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 38-47 cores)</summary>

```
1798109358 42
1798109363 42
1798109368 42
1798109373 42
1798109378 42
1798109383 42
1798109388 42
1798109393 42
1798109398 42
1798109403 47
1798109408 47
1798109413 47
1798109418 47
1798109423 47
1798109428 47
1798109433 47
1798109438 47
1798109443 47
1798109448 47
1798109453 38
```
</details>

---

