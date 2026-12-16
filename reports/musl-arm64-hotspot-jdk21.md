---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 16:19:26 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 9 |
| Allocations | 81 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 44-64 cores)</summary>

```
1797455722 46
1797455727 46
1797455732 46
1797455737 64
1797455742 64
1797455747 64
1797455752 44
1797455757 44
1797455762 44
1797455767 44
1797455772 44
1797455777 44
1797455782 44
1797455787 44
1797455792 44
1797455797 44
1797455802 44
1797455807 44
1797455812 44
1797455817 44
```
</details>

---

