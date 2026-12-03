---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-03 10:33:57 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 8 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 12 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 30-64 cores)</summary>

```
1796311688 64
1796311693 64
1796311698 35
1796311703 35
1796311708 35
1796311713 35
1796311718 35
1796311723 35
1796311728 35
1796311733 35
1796311738 35
1796311743 35
1796311748 35
1796311753 35
1796311758 35
1796311763 35
1796311768 35
1796311773 35
1796311778 35
1796311783 35
```
</details>

---

