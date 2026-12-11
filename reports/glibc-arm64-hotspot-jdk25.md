---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 10:49:10 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 8 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 52-64 cores)</summary>

```
1797003743 52
1797003748 52
1797003753 52
1797003758 59
1797003763 59
1797003768 59
1797003773 59
1797003778 59
1797003783 59
1797003788 59
1797003793 59
1797003798 59
1797003803 59
1797003808 59
1797003813 59
1797003818 59
1797003823 59
1797003828 59
1797003833 64
1797003838 64
```
</details>

---

