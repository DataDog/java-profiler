---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 10:54:35 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 39 |
| CPU Cores (end) | 26 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (3 unique values: 26-44 cores)</summary>

```
1796917654 39
1796917659 39
1796917664 44
1796917669 44
1796917674 44
1796917679 44
1796917684 44
1796917689 44
1796917694 26
1796917699 26
1796917704 26
1796917709 26
1796917714 26
1796917719 26
1796917724 26
1796917729 26
1796917734 26
1796917739 26
1796917744 26
1796917749 26
```
</details>

---

