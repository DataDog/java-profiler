---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 10:18:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 63 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (6 unique values: 61-78 cores)</summary>

```
1797347689 63
1797347694 63
1797347699 63
1797347704 63
1797347709 63
1797347714 65
1797347719 65
1797347724 65
1797347729 61
1797347734 61
1797347739 61
1797347744 61
1797347749 61
1797347754 61
1797347759 61
1797347764 61
1797347769 61
1797347774 61
1797347779 78
1797347784 78
```
</details>

---

