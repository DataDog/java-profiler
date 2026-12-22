---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 00:03:37 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 9 |
| CPU Cores (end) | 14 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (2 unique values: 9-14 cores)</summary>

```
1797915606 9
1797915611 9
1797915616 9
1797915621 9
1797915626 9
1797915631 9
1797915636 9
1797915641 9
1797915646 9
1797915651 9
1797915656 9
1797915661 9
1797915666 9
1797915671 9
1797915676 9
1797915681 9
1797915686 9
1797915691 9
1797915696 9
1797915701 14
```
</details>

---

