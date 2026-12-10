---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 10:56:32 EST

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
| CPU Cores (start) | 85 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 11 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (2 unique values: 83-85 cores)</summary>

```
1796917733 85
1796917738 85
1796917743 85
1796917748 85
1796917753 85
1796917758 85
1796917763 85
1796917768 85
1796917773 85
1796917778 85
1796917783 83
1796917788 83
1796917793 83
1796917798 83
1796917803 85
1796917808 85
1796917813 85
1796917818 85
1796917823 83
1796917828 83
```
</details>

---

