---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 07:33:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 38 |
| CPU Cores (end) | 29 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 12 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (5 unique values: 29-51 cores)</summary>

```
1797510527 38
1797510532 38
1797510537 38
1797510542 40
1797510547 40
1797510552 40
1797510557 40
1797510562 40
1797510567 40
1797510572 40
1797510577 42
1797510582 42
1797510587 42
1797510592 42
1797510597 42
1797510602 42
1797510607 42
1797510612 42
1797510617 42
1797510622 42
```
</details>

---

